// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_geometry.hpp"

#include <cmath>

namespace rexlib
{
namespace cuda
{

namespace detail
{

/// The relative rounding of the pseudo-inverse and the normal, computed in
/// double from a frame no closer to singular than singular_ratio: 2^-30.
constexpr double frame_rounding = 9.313225746154785e-10;

/// How close to singular, relative to the product of the squared lengths
/// of its steps, a frame may be and still be taken as a plane: 2^-20.
constexpr double singular_ratio = 9.5367431640625e-7;

/// How small, relative to the largest, a component of x_step may be and
/// still bound k_x: 2^-10.
constexpr double bounding_ratio = 9.765625e-4;

REXLIB_PORTABLE_FUNCTION inline
double absolute(double value) noexcept
{
	return value < 0.0 ? -value : value;
}

REXLIB_PORTABLE_FUNCTION inline
double larger(double a, double b) noexcept
{
	return a < b ? b : a;
}

} // namespace detail

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
slice_insertion_geometry<T> make_slice_insertion_geometry(
	const portable::slice_frame &frame,
	std::int32_t slice_extent,
	std::int32_t volume_extent,
	double window_reach
) noexcept
{
	slice_insertion_geometry<T> result{};
	const auto &x = frame.get_x_step();
	const auto &y = frame.get_y_step();
	for (int d = 0; d < 3; ++d)
	{
		if (!std::isfinite(x[d]) || !std::isfinite(y[d]))
		{
			return result;
		}
	}
	result.active = 1;

	const double epsilon = insertion_epsilon<T>::value;
	const double bound = detail::larger(epsilon, detail::frame_rounding);
	// Rounds a bound up past the rounding of its conversion to T.
	const double up = 1.0 + 4.0 * bound;
	const double half_slice = static_cast<double>(slice_extent / 2);
	const double half_volume = static_cast<double>(volume_extent / 2);

	double widest_step = 0.0;
	double widest_x = 0.0;
	for (int d = 0; d < 3; ++d)
	{
		result.x_step[d] = static_cast<T>(x[d]);
		widest_step = detail::larger(
			widest_step, detail::absolute(x[d]) + detail::absolute(y[d])
		);
		widest_x = detail::larger(widest_x, detail::absolute(x[d]));
	}

	// K rounds the row's base, the step, the product and the sum: within
	// 4 epsilon of the largest of its terms.
	const double margin = 4.0 * epsilon * (half_slice * widest_step + 1.0);
	const double reach = (window_reach + margin) * up;
	result.reach = static_cast<T>(reach);
	result.slack = static_cast<T>(4.0 * bound);

	for (int d = 0; d < 3; ++d)
	{
		const auto magnitude = detail::absolute(x[d]);
		result.inverse_x_step[d] =
			magnitude > widest_x * detail::bounding_ratio && magnitude > 0.0
				? static_cast<T>(1.0 / x[d])
				: T(0);
		// A sample within the last shell has |k| < n / 2 + 1 / 2, so
		// |K_d| <= |k| hypot(x_d, y_d).
		result.disc[d] = static_cast<T>(
			((half_slice + 0.5) * std::hypot(x[d], y[d]) * up + reach) * up
		);
	}

	const double xx = x[0] * x[0] + x[1] * x[1] + x[2] * x[2];
	const double xy = x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
	const double yy = y[0] * y[0] + y[1] * y[1] + y[2] * y[2];
	const double determinant = xx * yy - xy * xy;
	const bool plane = xx > 0.0 && yy > 0.0 &&
		determinant > detail::singular_ratio * xx * yy;
	if (!plane)
	{
		result.rank = 0;
		return result;
	}
	result.rank = 2;

	// How far from its exact value a dot product with a voxel of the
	// volume, or with a point near one, may be computed.
	const double distance = reach + 8.0 * bound * (half_volume + 1.0 + reach);
	const double cross[3] = {
		x[1] * y[2] - x[2] * y[1],
		x[2] * y[0] - x[0] * y[2],
		x[0] * y[1] - x[1] * y[0]
	};
	const double cross_length = std::sqrt(
		cross[0] * cross[0] + cross[1] * cross[1] + cross[2] * cross[2]
	);
	double py_reach = 0.0;
	double normal_reach = 0.0;
	for (int d = 0; d < 3; ++d)
	{
		const double py = (xx * y[d] - xy * x[d]) / determinant;
		result.py[d] = static_cast<T>(py);
		py_reach += detail::absolute(py);
		const double normal = cross[d] / cross_length;
		result.normal[d] = static_cast<T>(normal);
		normal_reach += detail::absolute(normal);
	}
	result.py_spread = static_cast<T>(py_reach * distance * up);
	result.normal_limit = static_cast<T>(normal_reach * distance * up);
	return result;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool slice_meets_box(
	const slice_insertion_geometry<T> &geometry,
	const std::int32_t *low,
	const std::int32_t *high
) noexcept
{
	if (geometry.active == 0)
	{
		return false;
	}

	T center = T(0);
	T radius = T(0);
	for (int d = 0; d < 3; ++d)
	{
		const auto lowest = static_cast<T>(low[d]);
		const auto highest = static_cast<T>(high[d]);
		if (highest < -geometry.disc[d] || lowest > geometry.disc[d])
		{
			return false;
		}
		const auto normal = geometry.normal[d];
		center += normal * (T(0.5) * (lowest + highest));
		radius += (normal < T(0) ? -normal : normal) *
			(T(0.5) * (highest - lowest));
	}
	if (geometry.rank != 2)
	{
		return true;
	}

	const auto magnitude = center < T(0) ? -center : center;
	const auto limit = radius + geometry.normal_limit +
		geometry.slack * (magnitude + radius);
	return magnitude <= limit;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
bool slice_meets_voxel(
	const slice_insertion_geometry<T> &geometry,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z
) noexcept
{
	if (geometry.rank != 2)
	{
		return true;
	}
	const auto center = geometry.normal[0] * static_cast<T>(g_x) +
		geometry.normal[1] * static_cast<T>(g_y) +
		geometry.normal[2] * static_cast<T>(g_z);
	const auto magnitude = center < T(0) ? -center : center;
	return magnitude <= geometry.normal_limit + geometry.slack * magnitude;
}

} // namespace cuda
} // namespace rexlib
