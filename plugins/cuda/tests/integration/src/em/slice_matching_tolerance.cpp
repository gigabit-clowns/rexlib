// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_tolerance.hpp"

#include "ctf_tolerance.hpp"
#include "host_operand.hpp"
#include "slice_extraction_tolerance.hpp"

#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Which input of the matching is which.
enum input : std::size_t
{
	prior_input = 0,
	image_input = 1,
	volume_input = 2,
	transform_input = 3,
	shift_input = 4,
	ctf_input = 5,
	radial_input = 6,
	input_count = 7
};

/// The roundings of a term on both sides, but for its sums, in eps.
constexpr double term_roundings = 32.0;

/// What the hypotheses of an image with a slice add to the distance of
/// their score, whatever their shift, and the moduli of their terms.
struct pair_bounds
{
	double distance;
	double moduli;
};

/// The row-major index of a position of a broadcast batch among the
/// elements of the batch two operands broadcast to.
std::size_t get_joint_index(
	const host_operand &first,
	const host_operand &second,
	const std::vector<std::size_t> &batch
)
{
	const auto rank =
		std::max(first.get_batch_rank(), second.get_batch_rank());
	const auto skip = batch.size() - rank;
	std::size_t result = 0;
	for (std::size_t axis = 0; axis < rank; ++axis)
	{
		std::size_t extent = 1;
		for (const auto *operand : { &first, &second })
		{
			const auto own = operand->get_batch_rank();
			if (axis + own >= rank)
			{
				const auto own_extent = operand->get_extent(axis + own - rank);
				extent = extent == 1 ? own_extent : extent;
			}
		}
		const auto index = extent == 1 ? 0 : batch[skip + axis];
		result = result * extent + index;
	}
	return result;
}

template <typename T>
std::vector<double> measure(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision
)
{
	const std::array<std::size_t, input_count> core_ranks = {{
		0, 2, 3, 2, 1, 1, 1
	}};
	std::vector<host_operand> operands;
	operands.reserve(input_count);
	for (std::size_t i = 0; i < input_count; ++i)
	{
		operands.emplace_back(inputs[i], core_ranks[i]);
	}
	const auto &priors = operands[prior_input];
	const auto &images = operands[image_input];
	const auto &volumes = operands[volume_input];
	const auto &transforms = operands[transform_input];
	const auto &parameters = operands[ctf_input];
	const auto &radials = operands[radial_input];

	const auto n =
		static_cast<std::int32_t>(images.get_extent(images.get_batch_rank()));
	const auto h = n / 2 + 1;
	const auto epsilon =
		static_cast<double>(std::numeric_limits<T>::epsilon());
	const auto double_epsilon = std::numeric_limits<double>::epsilon();
	const auto infinity = std::numeric_limits<double>::infinity();

	// The broadcast batch of the hypotheses.
	std::size_t batch_rank = 0;
	for (const auto &operand : operands)
	{
		batch_rank = std::max(batch_rank, operand.get_batch_rank());
	}
	std::vector<std::size_t> batch_extents(batch_rank, 1);
	for (const auto &operand : operands)
	{
		const auto rank = operand.get_batch_rank();
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			// An extent of 1 broadcasts against any, 0 included.
			auto &extent_of = batch_extents[batch_rank - rank + axis];
			if (extent_of == 1)
			{
				extent_of = operand.get_extent(axis);
			}
		}
	}
	std::size_t batch_count = 1;
	for (const auto extent : batch_extents)
	{
		batch_count *= extent;
	}
	std::size_t score_count = 1;
	for (std::size_t axis = 0; axis < priors.get_batch_rank(); ++axis)
	{
		score_count *= priors.get_extent(axis);
	}

	const auto slices = measure_unweighted_slice_bounds(
		inputs[volume_input],
		inputs[transform_input],
		static_cast<std::size_t>(n),
		window,
		precision
	);
	const auto coefficients = em::make_ctf_phase_coefficients(
		optics,
		pixel_size,
		static_cast<std::size_t>(n)
	);

	// The samples of a slice the sides read, and how many they add in the
	// real type at most.
	std::int64_t sample_count = 0;
	for (std::int32_t row = 0; row < n; ++row)
	{
		for (std::int32_t k_x = 0; k_x < h; ++k_x)
		{
			const auto k_y = portable::signed_frequency(row, n);
			sample_count += portable::get_slice_shell(n, k_x, k_y) >= 0 ? 1 : 0;
		}
	}
	const auto rounding = epsilon * (
		term_roundings + 0.5 * static_cast<double>(n + sample_count)
	);

	const auto measure_pair = [&] (
		const std::vector<std::size_t> &batch,
		std::size_t slice
	)
	{
		const auto image_offset = images.locate(batch);
		const auto parameter_offset = parameters.locate(batch);
		const auto radial_offset = radials.locate(batch);
		std::array<double, 4> values{};
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			values[i] = parameters.read_real(
				parameter_offset +
				static_cast<std::ptrdiff_t>(i) * parameters.get_core_stride(0)
			);
		}
		const portable::contrast_transfer_function_2d<T> transfer(
			coefficients, values[0], values[1], values[2], values[3]
		);
		const ctf_distance transfer_distance(
			numerical_type_of<T>::value, coefficients, 2, values
		);
		const auto read_radial = [&] (std::int32_t shell)
		{
			return radials.read_real(
				radial_offset + shell * radials.get_core_stride(0)
			);
		};
		std::int32_t last_shell = -1;
		for (std::int32_t shell = 0; shell < h; ++shell)
		{
			// A weight that is not a number is not 0.
			if (!(read_radial(shell) == 0.0))
			{
				last_shell = shell;
			}
		}

		pair_bounds result{ 0.0, 0.0 };
		const auto *slice_distances =
			slices.distances.data() + slice * static_cast<std::size_t>(n * h);
		const auto *slice_moduli =
			slices.moduli.data() + slice * static_cast<std::size_t>(n * h);
		for (std::int32_t row = 0; row < n; ++row)
		{
			const auto k_y = portable::signed_frequency(row, n);
			for (std::int32_t k_x = 0; k_x < h; ++k_x)
			{
				const auto shell = portable::get_slice_shell(n, k_x, k_y);
				if (shell < 0 || shell > last_shell)
				{
					continue;
				}
				const auto weight =
					(k_x == 0 ? 1.0 : 2.0) * std::abs(read_radial(shell));
				const auto delta = transfer_distance(
					static_cast<double>(k_x),
					static_cast<double>(k_y)
				);
				const auto c = delta + std::abs(static_cast<double>(
					transfer(static_cast<T>(k_x), static_cast<T>(k_y))
				));
				const auto parts = images.read_parts(
					image_offset +
					row * images.get_core_stride(0) +
					k_x * images.get_core_stride(1)
				);
				const auto x = parts[0] + parts[1];
				const auto slice_distance = slice_distances[row * h + k_x];
				const auto s = slice_moduli[row * h + k_x] + slice_distance;
				const auto p = c * s;
				const auto p_distance = c * slice_distance + delta * s;
				result.distance += weight *
					(2.0 * p_distance * (x + p) + p_distance * p_distance);
				result.moduli += weight * (2.0 * p * x + p * p);
			}
		}
		result.distance += rounding * result.moduli;
		return result;
	};

	std::vector<double> distances(score_count, 0.0);
	std::vector<double> moduli(score_count, 0.0);
	std::vector<std::size_t> counts(score_count, 0);
	std::map<std::array<std::size_t, 4>, pair_bounds> pairs;
	std::vector<std::size_t> batch(batch_rank, 0);
	for (std::size_t element = 0; element < batch_count; ++element)
	{
		const auto score = priors.get_batch_index(batch);
		const auto prior = priors.read_real(priors.locate(batch));
		if (prior != -infinity)
		{
			const auto slice = get_joint_index(volumes, transforms, batch);
			const std::array<std::size_t, 4> key = {{
				slice,
				images.get_batch_index(batch),
				parameters.get_batch_index(batch),
				radials.get_batch_index(batch)
			}};
			auto found = pairs.find(key);
			if (found == pairs.end())
			{
				found = pairs.emplace(key, measure_pair(batch, slice)).first;
			}
			distances[score] += found->second.distance;
			moduli[score] += found->second.moduli;
			++counts[score];
		}

		for (auto axis = batch_rank; axis-- > 0;)
		{
			if (++batch[axis] < batch_extents[axis])
			{
				break;
			}
			batch[axis] = 0;
		}
	}

	// The sums in double and the rounding of the score.
	std::fill(batch.begin(), batch.end(), 0);
	std::vector<bool> finished(score_count, false);
	for (std::size_t element = 0; element < batch_count; ++element)
	{
		const auto score = priors.get_batch_index(batch);
		if (!finished[score])
		{
			finished[score] = true;
			const auto prior = priors.read_real(priors.locate(batch));
			if (prior != -infinity)
			{
				const auto whole =
					std::abs(prior) + moduli[score] + distances[score];
				distances[score] += whole * (
					epsilon +
					4.0 * static_cast<double>(counts[score]) * double_epsilon
				);
			}
			if (!(distances[score] < infinity))
			{
				distances[score] = infinity;
			}
		}

		for (auto axis = batch_rank; axis-- > 0;)
		{
			if (++batch[axis] < batch_extents[axis])
			{
				break;
			}
			batch[axis] = 0;
		}
	}
	return distances;
}

} // anonymous namespace

std::vector<double> measure_slice_matching_distances(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision
)
{
	if (inputs.size() != input_count)
	{
		throw std::invalid_argument(
			"measure_slice_matching_distances: A matching has seven inputs."
		);
	}
	switch (inputs[prior_input].get_descriptor().get_data_type())
	{
	case numerical_type::float32:
		return measure<float>(inputs, window, optics, pixel_size, precision);
	case numerical_type::float64:
		return measure<double>(inputs, window, optics, pixel_size, precision);
	default:
		throw std::invalid_argument(
			"measure_slice_matching_distances: The scores are float32 or "
			"float64."
		);
	}
}

tolerance make_slice_matching_tolerance(
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision
)
{
	return tolerance::make_within_distances(
		[window, optics, pixel_size, precision] (
			span<const const_array_ref> inputs
		)
		{
			return measure_slice_matching_distances(
				inputs,
				window,
				optics,
				pixel_size,
				precision
			);
		}
	);
}

} // namespace cuda
} // namespace rexlib
