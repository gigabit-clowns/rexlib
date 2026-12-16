// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_tolerance.hpp"

#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

/// An operand read on the host: its batch and its core.
class host_operand
{
public:
	host_operand(const const_array_ref &array, std::size_t core_rank)
		: m_type(array.get_descriptor().get_data_type())
		, m_base(static_cast<const unsigned char*>(get_host_data(array)))
		, m_offset(array.get_descriptor().get_layout().get_offset())
		, m_core_rank(core_rank)
	{
		const auto &layout = array.get_descriptor().get_layout();
		layout.get_extents(m_extents);
		layout.get_strides(m_strides);
		if (m_extents.size() < core_rank)
		{
			throw std::invalid_argument(
				"measure_slice_insertion_distances: An operand has fewer "
				"axes than its core."
			);
		}
	}

	numerical_type get_type() const noexcept
	{
		return m_type;
	}

	std::size_t get_batch_rank() const noexcept
	{
		return m_extents.size() - m_core_rank;
	}

	std::size_t get_extent(std::size_t axis) const noexcept
	{
		return m_extents[axis];
	}

	/// Where the core is at a position of the broadcast batch.
	std::ptrdiff_t locate(const std::vector<std::size_t> &batch) const
	{
		const auto rank = get_batch_rank();
		const auto skip = batch.size() - rank;
		auto offset = m_offset;
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			const auto index = m_extents[axis] == 1 ? 0 : batch[skip + axis];
			offset += static_cast<std::ptrdiff_t>(index) * m_strides[axis];
		}
		return offset;
	}

	/// The stride of a core axis, in elements.
	std::ptrdiff_t get_core_stride(std::size_t axis) const noexcept
	{
		return m_strides[get_batch_rank() + axis];
	}

	double read_real(std::ptrdiff_t offset) const
	{
		const auto size = static_cast<std::ptrdiff_t>(get_size(m_type));
		const auto *element = m_base + offset * size;
		if (m_type == numerical_type::float32)
		{
			return static_cast<double>(
				*reinterpret_cast<const float*>(element)
			);
		}
		return *reinterpret_cast<const double*>(element);
	}

	/// The moduli of the parts of a complex element, which bound its
	/// modulus within a factor of sqrt(2) and do not overflow.
	std::array<double, 2> read_parts(std::ptrdiff_t offset) const
	{
		const auto size = static_cast<std::ptrdiff_t>(get_size(m_type));
		const auto *element = m_base + offset * size;
		if (m_type == numerical_type::complex_float32)
		{
			const auto *parts = reinterpret_cast<const float*>(element);
			return {{
				std::abs(static_cast<double>(parts[0])),
				std::abs(static_cast<double>(parts[1]))
			}};
		}
		const auto *parts = reinterpret_cast<const double*>(element);
		return {{ std::abs(parts[0]), std::abs(parts[1]) }};
	}

private:
	numerical_type m_type;
	const unsigned char *m_base;
	std::ptrdiff_t m_offset;
	std::size_t m_core_rank;
	std::vector<std::size_t> m_extents;
	std::vector<std::ptrdiff_t> m_strides;
};

/// The taps of a window along one axis, around a coordinate.
struct axis_weights
{
	std::int32_t first;
	std::array<double, 16> weights;
};

/// The window in the real type T, placing as the CPU places.
template <typename T>
class window_weights
{
public:
	explicit window_weights(const em::gridding_window &window)
		: m_profile(window.get_profile())
		, m_table()
		, m_scale(0.0)
		, m_half_width(window.get_half_width())
		, m_step_count(0)
		, m_tap_count(1)
	{
		if (m_profile == em::gridding_profile::triangle)
		{
			m_tap_count = 2;
		}
		else if (m_profile == em::gridding_profile::kaiser_bessel)
		{
			const auto table = em::make_kaiser_bessel_table(
				window.get_half_width(),
				window.get_shape()
			);
			const auto &values = table.get_values();
			m_table.assign(values.begin(), values.end());
			m_scale = table.get_scale();
			m_step_count = table.get_step_count();
			m_tap_count = table.get_tap_count();
		}
	}

	std::int32_t get_tap_count() const noexcept
	{
		return m_tap_count;
	}

	axis_weights place(T coordinate) const
	{
		axis_weights result{};
		switch (m_profile)
		{
		case em::gridding_profile::box:
			fill(portable::box_window(), coordinate, result);
			break;
		case em::gridding_profile::triangle:
			fill(portable::triangle_window(), coordinate, result);
			break;
		case em::gridding_profile::kaiser_bessel:
		default:
			fill(
				portable::kaiser_bessel_window<T>(
					m_table.data(),
					m_step_count,
					static_cast<T>(m_scale),
					static_cast<T>(m_half_width),
					m_tap_count
				),
				coordinate,
				result
			);
			break;
		}
		return result;
	}

private:
	em::gridding_profile m_profile;
	std::vector<T> m_table;
	double m_scale;
	double m_half_width;
	std::int32_t m_step_count;
	std::int32_t m_tap_count;

	template <typename Window>
	void fill(
		const Window &window,
		T coordinate,
		axis_weights &result
	) const
	{
		result.first = window.get_first_voxel(coordinate);
		for (std::int32_t tap = 0; tap < m_tap_count; ++tap)
		{
			result.weights[static_cast<std::size_t>(tap)] = std::abs(
				static_cast<double>(
					window.get_weight(result.first, tap, coordinate)
				)
			);
		}
	}
};

/// The sums of a stored voxel: the moduli of its terms, bounds on what
/// either side forms of them, and their count.
struct voxel_sums
{
	double numerator = 0.0;
	double denominator = 0.0;
	double numerator_growth = 0.0;
	double denominator_growth = 0.0;
	double count = 0.0;
};

template <typename T>
std::vector<double> measure(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	std::size_t output
)
{
	const host_operand numerators(inputs[0], 3);
	const host_operand denominators(inputs[1], 3);
	const host_operand slices(inputs[2], 2);
	const host_operand transforms(inputs[3], 2);
	const host_operand shifts(inputs[4], 1);
	const host_operand weights(inputs[5], 0);
	const host_operand radials(inputs[6], 1);
	const std::array<const host_operand*, 7> operands = {{
		&numerators, &denominators, &slices, &transforms, &shifts, &weights,
		&radials
	}};
	const auto epsilon = static_cast<double>(std::numeric_limits<T>::epsilon());

	const auto accumulator_rank = numerators.get_batch_rank();
	const auto N = static_cast<std::int32_t>(
		numerators.get_extent(accumulator_rank)
	);
	const auto n = static_cast<std::int32_t>(
		slices.get_extent(slices.get_batch_rank())
	);
	const auto h = n / 2 + 1;
	const auto H = N / 2 + 1;
	const auto core_size =
		static_cast<std::size_t>(N) * static_cast<std::size_t>(N) *
		static_cast<std::size_t>(H);

	// The broadcast batch.
	std::size_t batch_rank = 0;
	for (const auto *operand : operands)
	{
		batch_rank = std::max(batch_rank, operand->get_batch_rank());
	}
	std::vector<std::size_t> batch_extents(batch_rank, 1);
	for (const auto *operand : operands)
	{
		const auto rank = operand->get_batch_rank();
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			auto &extent_of = batch_extents[batch_rank - rank + axis];
			if (extent_of == 1)
			{
				extent_of = operand->get_extent(axis);
			}
		}
	}
	std::size_t batch_count = 1;
	for (const auto extent : batch_extents)
	{
		batch_count *= extent;
	}
	std::size_t accumulator_count = 1;
	for (std::size_t axis = 0; axis < accumulator_rank; ++axis)
	{
		accumulator_count *= numerators.get_extent(axis);
	}

	// The accumulator pair of a position of the batch, row-major.
	const auto find_accumulator = [&] (const std::vector<std::size_t> &batch)
	{
		std::size_t index = 0;
		const auto skip = batch_rank - accumulator_rank;
		for (std::size_t axis = 0; axis < accumulator_rank; ++axis)
		{
			const auto extent = numerators.get_extent(axis);
			index = index * extent + (extent == 1 ? 0 : batch[skip + axis]);
		}
		return index;
	};

	std::vector<voxel_sums> sums(accumulator_count * core_size);
	const window_weights<T> placement(window);
	const auto taps = placement.get_tap_count();
	const auto reach = static_cast<double>(N / 2 + taps + 1);

	std::vector<std::size_t> batch(batch_rank, 0);
	for (std::size_t element = 0; element < batch_count; ++element)
	{
		const auto weight = weights.read_real(weights.locate(batch));
		if (weight != 0.0)
		{
			const auto transform_offset = transforms.locate(batch);
			const auto at = [&] (std::size_t row, std::size_t column)
			{
				return transforms.read_real(
					transform_offset +
					static_cast<std::ptrdiff_t>(row) *
						transforms.get_core_stride(0) +
					static_cast<std::ptrdiff_t>(column) *
						transforms.get_core_stride(1)
				);
			};
			const portable::slice_frame frame(
				{{ at(0, 0), at(0, 1), at(0, 2) }},
				{{ at(1, 0), at(1, 1), at(1, 2) }},
				static_cast<double>(N) / static_cast<double>(n)
			);
			const auto slice_offset = slices.locate(batch);
			const auto radial_offset = radials.locate(batch);
			auto *voxels = sums.data() + find_accumulator(batch) * core_size;

			for (std::int32_t row = 0; row < n; ++row)
			{
				const auto k_y = portable::signed_frequency(row, n);
				for (std::int32_t k_x = 0; k_x < h; ++k_x)
				{
					const auto shell = portable::get_slice_shell(n, k_x, k_y);
					const auto r = shell < 0 ? 0.0 : radials.read_real(
						radial_offset + shell * radials.get_core_stride(0)
					);
					if (r == 0.0)
					{
						continue;
					}
					const auto parts = slices.read_parts(
						slice_offset +
						row * slices.get_core_stride(0) +
						k_x * slices.get_core_stride(1)
					);
					const auto factor = std::abs(weight * r);
					const auto growth = std::max(1.0, std::abs(weight)) *
						std::max(1.0, std::abs(r));
					const auto sample_growth = growth *
						std::max(1.0, parts[0] + parts[1]);

					// K in T, as the CPU computes it.
					std::array<T, 3> coordinate{};
					bool inside = true;
					for (std::size_t axis = 0; axis < 3; ++axis)
					{
						const auto base = static_cast<T>(
							static_cast<double>(k_y) * frame.get_y_step()[axis]
						);
						const auto product = static_cast<T>(k_x) *
							static_cast<T>(frame.get_x_step()[axis]);
						coordinate[axis] = static_cast<T>(base + product);
						const auto value =
							static_cast<double>(coordinate[axis]);
						inside = inside && std::isfinite(value) &&
							std::abs(value) <= reach;
					}
					if (!inside)
					{
						continue;
					}

					// The sample at K and, for k_x > 0, at -K.
					for (int half = 0; half < (k_x > 0 ? 2 : 1); ++half)
					{
						std::array<axis_weights, 3> placed;
						for (std::size_t axis = 0; axis < 3; ++axis)
						{
							placed[axis] = placement.place(
								half == 0 ? coordinate[axis] : -coordinate[axis]
							);
						}
						for (std::int32_t tz = 0; tz < taps; ++tz)
						{
							for (std::int32_t ty = 0; ty < taps; ++ty)
							{
								for (std::int32_t tx = 0; tx < taps; ++tx)
								{
									const auto voxel =
										portable::find_stored_voxel(
											N,
											placed[0].first + tx,
											placed[1].first + ty,
											placed[2].first + tz
										);
									// The accumulators hold the sums at
									// the voxels with g_x >= 0, and the
									// alias -N / 2; a sum at another is
									// the conjugate of one at -g, which
									// the mirror of the sample adds.
									if (!voxel.present || voxel.conjugated)
									{
										continue;
									}
									const auto kappa =
										placed[0].weights[tx] *
										placed[1].weights[ty] *
										placed[2].weights[tz];
									auto &sum = voxels[
										(static_cast<std::size_t>(voxel.z) * N +
											static_cast<std::size_t>(voxel.y)) *
											H +
										static_cast<std::size_t>(voxel.x)
									];
									// A weight of 0 adds an exact 0, or a
									// NaN for a sample that is not finite.
									const auto scale = kappa * factor;
									const auto finite =
										std::isfinite(parts[0]) &&
										std::isfinite(parts[1]);
									if (scale != 0.0 || !finite)
									{
										sum.numerator += scale * parts[0];
										sum.numerator += scale * parts[1];
										sum.denominator += scale;
									}
									sum.numerator_growth += sample_growth;
									sum.denominator_growth += growth;
									sum.count += 1.0;
								}
							}
						}
					}
				}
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

	// The accumulators.
	constexpr double term_error = 64.0;
	constexpr double growth_margin = 8.0;
	const auto maximum = static_cast<double>(std::numeric_limits<T>::max());
	const auto infinity = std::numeric_limits<double>::infinity();
	const auto &accumulators = output == 0 ? numerators : denominators;
	std::vector<double> result(sums.size());
	std::vector<std::size_t> position(accumulator_rank, 0);
	for (std::size_t pair = 0; pair < accumulator_count; ++pair)
	{
		const auto base = accumulators.locate(position);
		for (std::int32_t z = 0; z < N; ++z)
		{
			for (std::int32_t y = 0; y < N; ++y)
			{
				for (std::int32_t x = 0; x < H; ++x)
				{
					const auto offset = base +
						z * accumulators.get_core_stride(0) +
						y * accumulators.get_core_stride(1) +
						x * accumulators.get_core_stride(2);
					double start = 0.0;
					if (output == 0)
					{
						const auto parts = accumulators.read_parts(offset);
						start = parts[0] + parts[1];
					}
					else
					{
						start = std::abs(accumulators.read_real(offset));
					}
					const auto index = pair * core_size +
						(static_cast<std::size_t>(z) * N +
							static_cast<std::size_t>(y)) * H +
						static_cast<std::size_t>(x);
					const auto &sum = sums[index];
					const auto terms =
						output == 0 ? sum.numerator : sum.denominator;
					const auto growth = output == 0
						? sum.numerator_growth
						: sum.denominator_growth;
					// The distance is infinite where a value either side
					// forms may overflow.
					const auto bounded =
						growth_margin * (start + growth) < maximum;
					result[index] = bounded
						? (2.0 * sum.count + term_error) * epsilon *
							(start + terms)
						: infinity;
				}
			}
		}
		for (auto axis = accumulator_rank; axis-- > 0;)
		{
			if (++position[axis] < accumulators.get_extent(axis))
			{
				break;
			}
			position[axis] = 0;
		}
	}
	return result;
}

} // anonymous namespace

std::vector<double> measure_slice_insertion_distances(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	std::size_t output
)
{
	if (inputs.size() != 7 || output > 1)
	{
		throw std::invalid_argument(
			"measure_slice_insertion_distances: An insertion has seven "
			"inputs and two outputs."
		);
	}
	return inputs[1].get_descriptor().get_data_type() == numerical_type::float32
		? measure<float>(inputs, window, output)
		: measure<double>(inputs, window, output);
}

tolerance make_slice_insertion_tolerance(
	const em::gridding_window &window,
	std::size_t output
)
{
	return tolerance::make_within_distances(
		[window, output] (span<const const_array_ref> inputs)
		{
			return measure_slice_insertion_distances(inputs, window, output);
		}
	).with_unspecified_special_values();
}

} // namespace cuda
} // namespace rexlib
