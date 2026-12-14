// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_tolerance.hpp"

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
#include <complex>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr double two_pi = 6.283185307179586476925286766559;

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
				"measure_slice_extraction_distances: An operand has fewer "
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

	std::complex<double> read_complex(std::ptrdiff_t offset) const
	{
		const auto size = static_cast<std::ptrdiff_t>(get_size(m_type));
		const auto *element = m_base + offset * size;
		if (m_type == numerical_type::complex_float32)
		{
			const auto *parts = reinterpret_cast<const float*>(element);
			return {
				static_cast<double>(parts[0]),
				static_cast<double>(parts[1])
			};
		}
		const auto *parts = reinterpret_cast<const double*>(element);
		return { parts[0], parts[1] };
	}

private:
	numerical_type m_type;
	const unsigned char *m_base;
	std::ptrdiff_t m_offset;
	std::size_t m_core_rank;
	std::vector<std::size_t> m_extents;
	std::vector<std::ptrdiff_t> m_strides;
};

/// The weights of a window along one axis, around a coordinate.
struct axis_weights
{
	std::int32_t first;
	std::vector<double> weights;
};

/// The window, evaluated in double.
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
			m_table = table.get_values();
			m_scale = table.get_scale();
			m_step_count = table.get_step_count();
			m_tap_count = table.get_tap_count();
		}
	}

	std::int32_t get_tap_count() const noexcept
	{
		return m_tap_count;
	}

	axis_weights place(double coordinate) const
	{
		axis_weights result;
		result.weights.resize(static_cast<std::size_t>(m_tap_count));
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
				portable::kaiser_bessel_window<double>(
					m_table.data(),
					m_step_count,
					m_scale,
					m_half_width,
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
	std::vector<double> m_table;
	double m_scale;
	double m_half_width;
	std::int32_t m_step_count;
	std::int32_t m_tap_count;

	template <typename Window>
	void fill(
		const Window &window,
		double coordinate,
		axis_weights &result
	) const
	{
		result.first = window.get_first_voxel(coordinate);
		for (std::int32_t tap = 0; tap < m_tap_count; ++tap)
		{
			result.weights[static_cast<std::size_t>(tap)] =
				std::abs(window.get_weight(result.first, tap, coordinate));
		}
	}
};

/// exp(2 pi i s C / N), s the sum of the frequencies of a voxel, reduced
/// exactly before it rounds.
std::complex<double> get_volume_phase(std::int32_t sum, std::int32_t extent)
{
	const auto product = static_cast<std::int64_t>(sum) * (extent / 2);
	auto m = product % extent;
	m = m < 0 ? m + extent : m;
	const auto angle =
		two_pi * static_cast<double>(m) / static_cast<double>(extent);
	return { std::cos(angle), std::sin(angle) };
}

/// The coordinate of a sample in T, as both backends compute it.
template <typename T>
double compute_coordinate(
	double y_step,
	double x_step,
	std::int32_t k_x,
	std::int32_t k_y
)
{
	const auto base = static_cast<T>(static_cast<double>(k_y) * y_step);
	const auto product = static_cast<T>(k_x) * static_cast<T>(x_step);
	return static_cast<double>(static_cast<T>(base + product));
}

} // anonymous namespace

std::vector<double> measure_slice_extraction_distances(
	const_array_ref volume,
	const_array_ref transform,
	const_array_ref radial,
	std::size_t extent,
	const em::gridding_window &window,
	em::weight_precision precision
)
{
	const host_operand volumes(volume, 3);
	const host_operand transforms(transform, 2);
	const host_operand radials(radial, 1);
	const auto is_single = transforms.get_type() == numerical_type::float32;
	const auto epsilon = is_single
		? static_cast<double>(std::numeric_limits<float>::epsilon())
		: std::numeric_limits<double>::epsilon();

	const auto volume_rank = volumes.get_batch_rank();
	const auto volume_extent = volumes.get_extent(volume_rank);
	const auto n = static_cast<std::int32_t>(extent);
	const auto N = static_cast<std::int32_t>(volume_extent);
	const auto h = static_cast<std::int32_t>(extent / 2 + 1);

	// The broadcast batch.
	const auto batch_rank = std::max(
		{ volume_rank, transforms.get_batch_rank(), radials.get_batch_rank() }
	);
	std::vector<std::size_t> batch_extents(batch_rank, 1);
	for (const auto *operand : { &volumes, &transforms, &radials })
	{
		const auto rank = operand->get_batch_rank();
		for (std::size_t axis = 0; axis < rank; ++axis)
		{
			// An extent of 1 broadcasts against any, 0 included.
			auto &extent_of = batch_extents[batch_rank - rank + axis];
			if (extent_of == 1)
			{
				extent_of = operand->get_extent(axis);
			}
		}
	}
	std::size_t batch_count = 1;
	for (const auto batch_extent : batch_extents)
	{
		batch_count *= batch_extent;
	}

	const window_weights weights(window);
	const auto taps = weights.get_tap_count();
	// complex128 has no linear texture on the device, which weighs it
	// exactly: held to the exact bound.
	const auto is_coarse = precision == em::weight_precision::coarse &&
		window.get_profile() == em::gridding_profile::triangle &&
		is_single;
	// What coarse lets each weight differ by.
	constexpr double coarse_weight_error = 1.0 / 128.0;
	const auto factor = static_cast<double>(taps * taps * taps + 8);
	const auto half = N / 2;
	const auto centre = static_cast<double>(n / 2);
	const auto volume_centre = static_cast<double>(half);

	std::vector<double> result;
	result.reserve(batch_count * static_cast<std::size_t>(n * h));
	std::vector<std::size_t> batch(batch_rank, 0);
	for (std::size_t element = 0; element < batch_count; ++element)
	{
		const auto volume_offset = volumes.locate(batch);
		const auto transform_offset = transforms.locate(batch);
		const auto radial_offset = radials.locate(batch);
		const auto at = [&] (std::size_t row, std::size_t column)
		{
			const auto row_stride = transforms.get_core_stride(0);
			const auto column_stride = transforms.get_core_stride(1);
			return transforms.read_real(
				transform_offset +
				static_cast<std::ptrdiff_t>(row) * row_stride +
				static_cast<std::ptrdiff_t>(column) * column_stride
			);
		};
		const std::array<double, 3> x_row = {{ at(0, 0), at(0, 1), at(0, 2) }};
		const std::array<double, 3> y_row = {{ at(1, 0), at(1, 1), at(1, 2) }};
		const portable::slice_frame frame(
			x_row,
			y_row,
			static_cast<double>(N) / static_cast<double>(n)
		);
		const auto shift_x = centre + at(0, 3);
		const auto shift_y = centre + at(1, 3);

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
					result.push_back(0.0);
					continue;
				}

				std::array<axis_weights, 3> placed;
				for (std::size_t axis = 0; axis < 3; ++axis)
				{
					const auto coordinate = is_single
						? compute_coordinate<float>(
							frame.get_y_step()[axis],
							frame.get_x_step()[axis],
							k_x,
							k_y
						)
						: compute_coordinate<double>(
							frame.get_y_step()[axis],
							frame.get_x_step()[axis],
							k_x,
							k_y
						);
					placed[axis] = weights.place(coordinate);
				}

				double moduli = 0.0;
				double magnitudes = 0.0;
				double volume_phase = 0.0;
				std::complex<double> sum = 0.0;
				for (std::int32_t tz = 0; tz < taps; ++tz)
				{
					for (std::int32_t ty = 0; ty < taps; ++ty)
					{
						for (std::int32_t tx = 0; tx < taps; ++tx)
						{
							const auto g_x = placed[0].first + tx;
							const auto g_y = placed[1].first + ty;
							const auto g_z = placed[2].first + tz;
							const auto voxel =
								portable::find_stored_voxel(N, g_x, g_y, g_z);
							if (!voxel.present)
							{
								continue;
							}
							auto value = volumes.read_complex(
								volume_offset +
								voxel.z * volumes.get_core_stride(0) +
								voxel.y * volumes.get_core_stride(1) +
								voxel.x * volumes.get_core_stride(2)
							);
							if (voxel.conjugated)
							{
								value = std::conj(value);
							}
							const auto kappa =
								placed[0].weights[
									static_cast<std::size_t>(tx)
								] *
								placed[1].weights[
									static_cast<std::size_t>(ty)
								] *
								placed[2].weights[
									static_cast<std::size_t>(tz)
								];
							const auto term = kappa * std::abs(value);
							moduli += term;
							magnitudes += std::abs(value);
							sum += kappa * value *
								get_volume_phase(g_x + g_y + g_z, N);
							volume_phase += term * two_pi *
								std::abs(static_cast<double>(g_x + g_y + g_z)) *
								volume_centre / static_cast<double>(N);
						}
					}
				}

				auto distance = factor * epsilon * moduli;
				if (is_coarse)
				{
					distance += coarse_weight_error * magnitudes;
				}
				if (!is_single)
				{
					const auto slice_phase = two_pi * (
						std::abs(k_x * shift_x) + std::abs(k_y * shift_y)
					) / static_cast<double>(n);
					distance += 2.0 * epsilon * slice_phase * std::abs(sum);
					if (N % 2 != 0)
					{
						distance += 2.0 * epsilon * volume_phase;
					}
				}
				result.push_back(std::abs(r) * distance);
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

	return result;
}

tolerance make_slice_extraction_tolerance(
	std::size_t extent,
	const em::gridding_window &window,
	em::weight_precision precision
)
{
	return tolerance::make_within_distances(
		[extent, window, precision] (span<const const_array_ref> inputs)
		{
			return measure_slice_extraction_distances(
				inputs[0],
				inputs[1],
				inputs[2],
				extent,
				window,
				precision
			);
		}
	).with_unspecified_special_values();
}

} // namespace cuda
} // namespace rexlib
