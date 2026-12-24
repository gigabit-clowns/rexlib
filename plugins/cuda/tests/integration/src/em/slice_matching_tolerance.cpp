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
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Which input of match_ctf_slices_likelihood is which.
enum matching_input : std::size_t
{
	prior_input = 0,
	matching_input_count = 7
};

/// Which input of correlate_ctf_slices is which.
enum correlation_input : std::size_t
{
	weight_input = 7,
	correlation_input_count = 9
};

/// Where a matching finds the inputs of its hypotheses.
struct input_indices
{
	std::size_t image;
	std::size_t volume;
	std::size_t transform;
	std::size_t ctf;
	std::size_t radial;
};

constexpr input_indices matching_indices = { 1, 2, 3, 5, 6 };
constexpr input_indices correlation_indices = { 2, 3, 4, 6, 8 };

/// The roundings of a term on both sides, but for its sums, in eps.
constexpr double term_roundings = 32.0;

/**
 * @brief What an image with a slice adds at each shell, per unit of the
 * weight of a hypothesis: the distances of the terms of its samples and
 * their moduli, but for their rounding.
 */
struct pair_shells
{
	/// sum of m |r| dP |X|.
	std::vector<double> cross_distances;
	/// sum of m |r| |P| |X|.
	std::vector<double> cross_moduli;
	/// sum of m |r| (2 |P| dP + dP^2).
	std::vector<double> power_distances;
	/// sum of m |r| |P|^2.
	std::vector<double> power_moduli;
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

/// The positions of a broadcast batch, in row-major order.
class batch_walk
{
public:
	explicit batch_walk(const std::vector<host_operand> &operands)
		: m_extents()
		, m_count(1)
	{
		std::size_t rank = 0;
		for (const auto &operand : operands)
		{
			rank = std::max(rank, operand.get_batch_rank());
		}
		m_extents.assign(rank, 1);
		for (const auto &operand : operands)
		{
			const auto own = operand.get_batch_rank();
			for (std::size_t axis = 0; axis < own; ++axis)
			{
				// An extent of 1 broadcasts against any, 0 included.
				auto &extent_of = m_extents[rank - own + axis];
				if (extent_of == 1)
				{
					extent_of = operand.get_extent(axis);
				}
			}
		}
		for (const auto extent : m_extents)
		{
			m_count *= extent;
		}
	}

	/// Call a function at each position, in order.
	template <typename Visit>
	void visit(Visit visit) const
	{
		std::vector<std::size_t> batch(m_extents.size(), 0);
		for (std::size_t element = 0; element < m_count; ++element)
		{
			visit(batch);
			for (auto axis = batch.size(); axis-- > 0;)
			{
				if (++batch[axis] < m_extents[axis])
				{
					break;
				}
				batch[axis] = 0;
			}
		}
	}

private:
	std::vector<std::size_t> m_extents;
	std::size_t m_count;
};

/// The elements of the batch of an operand.
std::size_t count_batch(const host_operand &operand)
{
	std::size_t result = 1;
	for (std::size_t axis = 0; axis < operand.get_batch_rank(); ++axis)
	{
		result *= operand.get_extent(axis);
	}
	return result;
}

/// The samples of a slice the sides read.
std::int64_t count_samples(std::int32_t n)
{
	std::int64_t result = 0;
	for (std::int32_t row = 0; row < n; ++row)
	{
		for (std::int32_t k_x = 0; k_x < n / 2 + 1; ++k_x)
		{
			const auto k_y = portable::signed_frequency(row, n);
			result += portable::get_slice_shell(n, k_x, k_y) >= 0 ? 1 : 0;
		}
	}
	return result;
}

/// What the images, the slices, the CTFs and the radial weights of a
/// matching add at each shell, per image with a slice.
template <typename T>
class pair_measure
{
public:
	pair_measure(
		span<const const_array_ref> inputs,
		const std::vector<host_operand> &operands,
		const input_indices &indices,
		const em::gridding_window &window,
		const em::ctf_optics &optics,
		double pixel_size,
		em::weight_precision precision
	)
		: m_images(operands[indices.image])
		, m_volumes(operands[indices.volume])
		, m_transforms(operands[indices.transform])
		, m_parameters(operands[indices.ctf])
		, m_radials(operands[indices.radial])
		, m_n(static_cast<std::int32_t>(
			m_images.get_extent(m_images.get_batch_rank())
		))
		, m_slices(measure_unweighted_slice_bounds(
			inputs[indices.volume],
			inputs[indices.transform],
			static_cast<std::size_t>(m_n),
			window,
			precision
		))
		, m_coefficients(em::make_ctf_phase_coefficients(
			optics,
			pixel_size,
			static_cast<std::size_t>(m_n)
		))
		, m_pairs()
	{
	}

	std::int32_t get_extent() const noexcept
	{
		return m_n;
	}

	/// The key of the image and the slice of a position of the batch.
	std::array<std::size_t, 4> get_key(
		const std::vector<std::size_t> &batch
	) const
	{
		return {{
			get_joint_index(m_volumes, m_transforms, batch),
			m_images.get_batch_index(batch),
			m_parameters.get_batch_index(batch),
			m_radials.get_batch_index(batch)
		}};
	}

	/// What the image and the slice of a position of the batch add.
	const pair_shells& measure(const std::vector<std::size_t> &batch)
	{
		const auto key = get_key(batch);
		auto found = m_pairs.find(key);
		if (found == m_pairs.end())
		{
			found = m_pairs.emplace(key, measure_pair(batch, key[0])).first;
		}
		return found->second;
	}

private:
	const host_operand &m_images;
	const host_operand &m_volumes;
	const host_operand &m_transforms;
	const host_operand &m_parameters;
	const host_operand &m_radials;
	std::int32_t m_n;
	slice_bounds m_slices;
	portable::ctf_phase_coefficients m_coefficients;
	std::map<std::array<std::size_t, 4>, pair_shells> m_pairs;

	pair_shells measure_pair(
		const std::vector<std::size_t> &batch,
		std::size_t slice
	) const
	{
		const auto n = m_n;
		const auto h = n / 2 + 1;
		const auto image_offset = m_images.locate(batch);
		const auto parameter_offset = m_parameters.locate(batch);
		const auto radial_offset = m_radials.locate(batch);
		std::array<double, 4> values{};
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			values[i] = m_parameters.read_real(
				parameter_offset +
				static_cast<std::ptrdiff_t>(i) * m_parameters.get_core_stride(0)
			);
		}
		const portable::contrast_transfer_function_2d<T> transfer(
			m_coefficients, values[0], values[1], values[2], values[3]
		);
		const ctf_distance transfer_distance(
			numerical_type_of<T>::value, m_coefficients, 2, values
		);
		const auto read_radial = [&] (std::int32_t shell)
		{
			return m_radials.read_real(
				radial_offset + shell * m_radials.get_core_stride(0)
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

		const auto shells = static_cast<std::size_t>(h);
		pair_shells result{
			std::vector<double>(shells, 0.0),
			std::vector<double>(shells, 0.0),
			std::vector<double>(shells, 0.0),
			std::vector<double>(shells, 0.0)
		};
		const auto plane = static_cast<std::size_t>(n * h);
		const auto *slice_distances =
			m_slices.distances.data() + slice * plane;
		const auto *slice_moduli = m_slices.moduli.data() + slice * plane;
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
				const auto parts = m_images.read_parts(
					image_offset +
					row * m_images.get_core_stride(0) +
					k_x * m_images.get_core_stride(1)
				);
				const auto x = parts[0] + parts[1];
				const auto slice_distance = slice_distances[row * h + k_x];
				const auto s = slice_moduli[row * h + k_x] + slice_distance;
				const auto p = c * s;
				const auto p_distance = c * slice_distance + delta * s;
				const auto at = static_cast<std::size_t>(shell);
				result.cross_distances[at] += weight * p_distance * x;
				result.cross_moduli[at] += weight * p * x;
				result.power_distances[at] += weight *
					(2.0 * p * p_distance + p_distance * p_distance);
				result.power_moduli[at] += weight * p * p;
			}
		}
		return result;
	}
};

/// The operands of a matching, each with the rank of its core.
std::vector<host_operand> read_operands(
	span<const const_array_ref> inputs,
	span<const std::size_t> core_ranks
)
{
	std::vector<host_operand> result;
	result.reserve(core_ranks.size());
	for (std::size_t i = 0; i < core_ranks.size(); ++i)
	{
		result.emplace_back(inputs[i], core_ranks[i]);
	}
	return result;
}

template <typename T>
std::vector<double> measure_scores(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision
)
{
	const std::array<std::size_t, matching_input_count> core_ranks = {{
		0, 2, 3, 2, 1, 1, 1
	}};
	const auto operands = read_operands(inputs, make_span(core_ranks));
	const auto &priors = operands[prior_input];
	pair_measure<T> pairs(
		inputs, operands, matching_indices, window, optics, pixel_size,
		precision
	);
	const auto n = pairs.get_extent();
	const auto epsilon =
		static_cast<double>(std::numeric_limits<T>::epsilon());
	const auto double_epsilon = std::numeric_limits<double>::epsilon();
	const auto infinity = std::numeric_limits<double>::infinity();

	// The sides add the terms in the real type before they add their sums
	// in double: the CPU the n rows of a column of the half spectrum, the
	// device the samples of a part of the slice, at most the K of the
	// slice.
	const auto rounding = epsilon * (
		term_roundings + 0.5 * static_cast<double>(n + count_samples(n))
	);

	const auto score_count = count_batch(priors);
	std::vector<double> distances(score_count, 0.0);
	std::vector<double> moduli(score_count, 0.0);
	std::vector<std::size_t> counts(score_count, 0);
	const batch_walk walk(operands);
	walk.visit([&] (const std::vector<std::size_t> &batch)
	{
		const auto prior = priors.read_real(priors.locate(batch));
		if (prior == -infinity)
		{
			return;
		}
		const auto score = priors.get_batch_index(batch);
		const auto &shells = pairs.measure(batch);
		for (std::size_t shell = 0; shell < shells.cross_moduli.size(); ++shell)
		{
			const auto pair_moduli =
				2.0 * shells.cross_moduli[shell] + shells.power_moduli[shell];
			distances[score] +=
				2.0 * shells.cross_distances[shell] +
				shells.power_distances[shell] +
				rounding * pair_moduli;
			moduli[score] += pair_moduli;
		}
		++counts[score];
	});

	// The sums in double and the rounding of the score.
	std::vector<bool> finished(score_count, false);
	walk.visit([&] (const std::vector<std::size_t> &batch)
	{
		const auto score = priors.get_batch_index(batch);
		if (finished[score])
		{
			return;
		}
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
	});
	return distances;
}

/// The shifts whose factors a side sums in the real type before it adds
/// a term at a sample: those of an image with a slice, and an element.
struct shift_group
{
	/// The sum of the moduli of their weights.
	double weight;
	std::size_t count;
};

template <typename T>
std::vector<double> measure_shells(
	span<const const_array_ref> inputs,
	std::size_t output,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision
)
{
	const std::array<std::size_t, correlation_input_count> core_ranks = {{
		1, 1, 2, 3, 2, 1, 1, 0, 1
	}};
	const auto operands = read_operands(inputs, make_span(core_ranks));
	const auto &accumulators = operands[output];
	const auto &weights = operands[weight_input];
	pair_measure<T> pairs(
		inputs, operands, correlation_indices, window, optics, pixel_size,
		precision
	);
	const auto n = pairs.get_extent();
	const auto shells = static_cast<std::size_t>(n / 2 + 1);
	const auto epsilon =
		static_cast<double>(std::numeric_limits<T>::epsilon());
	const auto double_epsilon = std::numeric_limits<double>::epsilon();
	const auto infinity = std::numeric_limits<double>::infinity();
	// The samples of each shell.
	std::vector<double> shell_samples(shells, 0.0);
	for (std::int32_t row = 0; row < n; ++row)
	{
		for (std::int32_t k_x = 0; k_x < n / 2 + 1; ++k_x)
		{
			const auto shell = portable::get_slice_shell(
				n, k_x, portable::signed_frequency(row, n)
			);
			if (shell >= 0)
			{
				shell_samples[static_cast<std::size_t>(shell)] += 1.0;
			}
		}
	}

	// The live shifts of each image with a slice, by element.
	const auto element_count = count_batch(accumulators);
	std::map<std::pair<std::array<std::size_t, 4>, std::size_t>, shift_group>
		groups;
	std::map<std::array<std::size_t, 4>, std::vector<std::size_t>> positions;
	const batch_walk walk(operands);
	walk.visit([&] (const std::vector<std::size_t> &batch)
	{
		const auto weight = weights.read_real(weights.locate(batch));
		if (weight == 0.0)
		{
			return;
		}
		const auto key = pairs.get_key(batch);
		auto &group = groups[{ key, accumulators.get_batch_index(batch) }];
		if (group.count == 0)
		{
			auto &first = positions[key];
			if (first.empty())
			{
				first = batch;
			}
		}
		group.weight += std::abs(weight);
		++group.count;
	});

	std::vector<double> distances(element_count * shells, 0.0);
	std::vector<double> moduli(element_count * shells, 0.0);
	std::vector<double> counts(element_count, 0.0);
	for (const auto &entry : groups)
	{
		const auto &key = entry.first.first;
		const auto element = entry.first.second;
		const auto &group = entry.second;
		const auto &pair = pairs.measure(positions[key]);
		// The factor of the shifts adds its count of terms in the real
		// type, each within a modulus of its weight.
		const auto rounding = epsilon * (
			term_roundings +
			(output == 0 ? 0.5 * static_cast<double>(group.count) : 0.0)
		);
		const auto &pair_distances =
			output == 0 ? pair.cross_distances : pair.power_distances;
		const auto &pair_moduli =
			output == 0 ? pair.cross_moduli : pair.power_moduli;
		for (std::size_t shell = 0; shell < shells; ++shell)
		{
			const auto at = element * shells + shell;
			distances[at] += group.weight *
				(pair_distances[shell] + rounding * pair_moduli[shell]);
			moduli[at] += group.weight * pair_moduli[shell];
		}
		counts[element] += static_cast<double>(group.count);
	}

	// The sums in double, which add at most a term per sample of the shell
	// and hypothesis on each side, and the rounding of the output.
	std::vector<bool> finished(element_count, false);
	walk.visit([&] (const std::vector<std::size_t> &batch)
	{
		const auto element = accumulators.get_batch_index(batch);
		if (finished[element])
		{
			return;
		}
		finished[element] = true;
		const auto offset = accumulators.locate(batch);
		for (std::size_t shell = 0; shell < shells; ++shell)
		{
			const auto at = element * shells + shell;
			const auto accumulator = accumulators.read_real(
				offset +
				static_cast<std::ptrdiff_t>(shell) *
				accumulators.get_core_stride(0)
			);
			const auto whole =
				std::abs(accumulator) + moduli[at] + distances[at];
			distances[at] += whole * (
				epsilon +
				2.0 * (shell_samples[shell] + counts[element]) *
				double_epsilon
			);
			if (!(distances[at] < infinity))
			{
				distances[at] = infinity;
			}
		}
	});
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
	if (inputs.size() != matching_input_count)
	{
		throw std::invalid_argument(
			"measure_slice_matching_distances: A matching has seven inputs."
		);
	}
	switch (inputs[prior_input].get_descriptor().get_data_type())
	{
	case numerical_type::float32:
		return measure_scores<float>(
			inputs, window, optics, pixel_size, precision
		);
	case numerical_type::float64:
		return measure_scores<double>(
			inputs, window, optics, pixel_size, precision
		);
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

std::vector<double> measure_slice_correlation_distances(
	span<const const_array_ref> inputs,
	std::size_t output,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision
)
{
	if (inputs.size() != correlation_input_count || output > 1)
	{
		throw std::invalid_argument(
			"measure_slice_correlation_distances: A correlation has nine "
			"inputs and two outputs."
		);
	}
	switch (inputs[output].get_descriptor().get_data_type())
	{
	case numerical_type::float32:
		return measure_shells<float>(
			inputs, output, window, optics, pixel_size, precision
		);
	case numerical_type::float64:
		return measure_shells<double>(
			inputs, output, window, optics, pixel_size, precision
		);
	default:
		throw std::invalid_argument(
			"measure_slice_correlation_distances: The sums are float32 or "
			"float64."
		);
	}
}

tolerance make_slice_correlation_tolerance(
	std::size_t output,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision
)
{
	return tolerance::make_within_distances(
		[output, window, optics, pixel_size, precision] (
			span<const const_array_ref> inputs
		)
		{
			return measure_slice_correlation_distances(
				inputs,
				output,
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
