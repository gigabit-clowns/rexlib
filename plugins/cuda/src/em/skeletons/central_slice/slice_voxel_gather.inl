// SPDX-License-Identifier: GPL-3.0-only

#include "slice_voxel_gather.hpp"

#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp>

#include <cmath>

namespace rexlib
{
namespace cuda
{

REXLIB_PORTABLE_FUNCTION inline
float unfused_placement::operator()(
	float base,
	float k,
	float step
) const noexcept
{
#ifdef __CUDA_ARCH__
	return __fadd_rn(base, __fmul_rn(k, step));
#else
	return base + k * step;
#endif
}

REXLIB_PORTABLE_FUNCTION inline
double unfused_placement::operator()(
	double base,
	double k,
	double step
) const noexcept
{
#ifdef __CUDA_ARCH__
	return __dadd_rn(base, __dmul_rn(k, step));
#else
	return base + k * step;
#endif
}

namespace detail
{

/**
 * @brief Convert the ends of an interval of frequencies to integers,
 * clamped to [-limit, limit] before the conversion.
 *
 * @return bool Whether the interval holds an integer.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool clamp_frequencies(
	T low,
	T high,
	std::int32_t limit,
	std::int32_t &begin,
	std::int32_t &end
) noexcept
{
	const auto bound = static_cast<T>(limit);
	// A NaN fails both tests and leaves the interval empty.
	if (!(low <= high) || !(high >= -bound) || !(low <= bound))
	{
		return false;
	}
	low = low < -bound ? -bound : low;
	high = high > bound ? bound : high;
	begin = static_cast<std::int32_t>(std::ceil(low));
	end = static_cast<std::int32_t>(std::floor(high));
	return begin <= end;
}

} // namespace detail

template <typename T, typename Window, typename Placement>
REXLIB_PORTABLE_FUNCTION inline
void gather_slice_voxel(
	const slice_insertion_geometry<T> &geometry,
	const prepared_slice_view<T> &slice,
	const Window &window,
	const Placement &placement,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z,
	T &real,
	T &imaginary,
	T &denominator
) noexcept
{
	// Most voxels of a tile lie off the plane of a slice that crosses it.
	if (!slice_meets_voxel(geometry, g_x, g_y, g_z))
	{
		return;
	}

	const auto n = slice.extent;
	const auto h = n / 2 + 1;
	const auto limit = n / 2;
	const T g[3] = {
		static_cast<T>(g_x), static_cast<T>(g_y), static_cast<T>(g_z)
	};
	const std::int32_t voxel[3] = { g_x, g_y, g_z };
	const auto reach = geometry.reach;
	const auto slack = geometry.slack;
	const auto taps = window.get_tap_count();

	T row_low = static_cast<T>(-limit);
	T row_high = static_cast<T>(limit);
	if (geometry.rank == 2)
	{
		const auto center = geometry.py[0] * g[0] + geometry.py[1] * g[1] +
			geometry.py[2] * g[2];
		row_low = center - geometry.py_spread;
		row_high = center + geometry.py_spread;
	}
	std::int32_t k_y_begin = 0;
	std::int32_t k_y_end = 0;
	if (
		!detail::clamp_frequencies(
			row_low, row_high, limit, k_y_begin, k_y_end
		)
	)
	{
		return;
	}

	for (auto k_y = k_y_begin; k_y <= k_y_end; ++k_y)
	{
		const auto row = k_y < 0 ? k_y + n : k_y;
		const auto *base = slice.row_bases + 3 * row;

		// The k_x with |g_d - base_d - k_x x_step_d| <= reach along every
		// axis that bounds it.
		T low = static_cast<T>(-limit);
		T high = static_cast<T>(limit);
		for (int d = 0; d < 3; ++d)
		{
			const auto inverse = geometry.inverse_x_step[d];
			if (inverse == T(0))
			{
				continue;
			}
			const auto offset = g[d] - base[d];
			const auto magnitude = (offset < T(0) ? -offset : offset) + reach;
			// The rounding of the offset and of the products, relative to
			// the terms.
			const auto widened = (reach + slack * magnitude) *
				(inverse < T(0) ? -inverse : inverse);
			const auto middle = offset * inverse;
			low = middle - widened > low ? middle - widened : low;
			high = middle + widened < high ? middle + widened : high;
		}
		std::int32_t k_x_begin = 0;
		std::int32_t k_x_end = 0;
		if (!detail::clamp_frequencies(low, high, limit, k_x_begin, k_x_end))
		{
			continue;
		}

		for (auto k_x = k_x_begin; k_x <= k_x_end; ++k_x)
		{
			const auto shell = portable::get_slice_shell(n, k_x, k_y);
			if (shell < 0 || slice.shells[shell] == 0)
			{
				continue;
			}

			T kappa = T(1);
			bool reached = true;
			const auto k = static_cast<T>(k_x);
			for (int d = 0; d < 3; ++d)
			{
				const auto position =
					placement(base[d], k, geometry.x_step[d]);
				const auto first = window.get_first_voxel(position);
				const auto tap = voxel[d] - first;
				if (tap < 0 || tap >= taps)
				{
					reached = false;
					break;
				}
				kappa *= window.get_weight(first, tap, position);
			}
			if (!reached)
			{
				continue;
			}

			// The slice holds k_x < 0 as the conjugate of -k.
			const auto element = k_x >= 0
				? static_cast<std::int64_t>(row) * h + k_x
				: static_cast<std::int64_t>(k_y > 0 ? n - k_y : -k_y) * h - k_x;
			const auto sign = k_x >= 0 ? T(1) : T(-1);
			real += kappa * slice.values[2 * element];
			imaginary += kappa * (sign * slice.values[2 * element + 1]);
			denominator += kappa * slice.weights[element];
		}
	}
}

} // namespace cuda
} // namespace rexlib
