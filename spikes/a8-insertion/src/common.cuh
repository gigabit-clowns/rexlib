// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike: what every variant shares. Not library code.

#pragma once

#ifdef __CUDACC__
	#define REXLIB_PORTABLE_FUNCTION __host__ __device__
	#define SPIKE_HD __host__ __device__
#else
	#define REXLIB_PORTABLE_FUNCTION
	#define SPIKE_HD
#endif

// The library's own point forms, header only: the windows WP2 will use,
// the shell rule and the stored-voxel rule.
#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp>
#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp>
#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp>
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp>
#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp>

#include <cmath>
#include <cstdint>

namespace spike
{

enum window_kind : int
{
	window_box = 0,
	window_linear = 1,
	window_kaiser_bessel = 2
};

// The window as kernels receive it. The table is the Kaiser-Bessel table
// (step_count + 3 entries), null for the other windows.
template <typename T>
struct window_parameters
{
	const T *table;
	std::int32_t step_count;
	T scale;
	T half_width;
	std::int32_t tap_count;
	// Every voxel a sample reaches lies within this distance of it along
	// each axis, with a margin for the rounding of the position.
	T reach;
};

template <int Kind, typename T>
struct window_of;

template <typename T>
struct window_of<window_box, T>
{
	using type = rexlib::portable::box_window;
	SPIKE_HD static type make(const window_parameters<T> &, const T *)
	{
		return type{};
	}
	static constexpr int max_taps = 1;
};

template <typename T>
struct window_of<window_linear, T>
{
	using type = rexlib::portable::triangle_window;
	SPIKE_HD static type make(const window_parameters<T> &, const T *)
	{
		return type{};
	}
	static constexpr int max_taps = 2;
};

template <typename T>
struct window_of<window_kaiser_bessel, T>
{
	using type = rexlib::portable::kaiser_bessel_window<T>;
	SPIKE_HD static type make(const window_parameters<T> &p, const T *table)
	{
		return type(table, p.step_count, p.scale, p.half_width, p.tap_count);
	}
	static constexpr int max_taps = 4;
};

// The geometry of one prepared slice. K = mx k_x + my k_y is where the
// frequency k lands in the volume, in voxels.
template <typename T>
struct slice_geometry
{
	T mx[3];
	T my[3];
	// The second row of the pseudo-inverse of [mx my]: k_y = py . K for a
	// K on the plane; py_reach = sum |py_d|.
	T py[3];
	T py_reach;
	// 1 / mx_d, or 0 where mx_d is too small to bound k_x.
	T inverse_mx[3];
	// The unit normal of the plane and sum |nu_d|.
	T nu[3];
	T nu_reach;
	// The half extents of the slice's disc in the volume, per axis.
	T disc[3];
	// The axis along which |nu| is largest.
	std::int32_t dominant;
	// 0 when every weight of the slice is 0: it is not read.
	std::int32_t active;
};

// What every insertion kernel receives.
template <typename T>
struct insertion_case
{
	std::int32_t n;            // image extent
	std::int32_t h;            // n / 2 + 1
	std::int32_t extent;       // N
	std::int32_t half_extent;  // N / 2 + 1
	std::int32_t accumulators; // K
	std::int32_t slices;       // B per accumulator
	const slice_geometry<T> *geometry; // K * B
	const T *values;   // prepared numerator samples, (re, im), K * B * n * h
	const T *weights;  // prepared denominator weights, K * B * n * h
	T *numerator;      // (re, im), K * N * N * (N / 2 + 1)
	T *denominator;    // K * N * N * (N / 2 + 1)
	window_parameters<T> window;
	int kind;
	// The tile edge and the threads of a block, for S3 and S3c.
	int tile;
	int threads;
	// Accumulate |value| in place of the value (S3 only): the error scale.
	bool magnitude;
};

SPIKE_HD inline std::int64_t volume_size(std::int32_t extent)
{
	return static_cast<std::int64_t>(extent) * extent * (extent / 2 + 1);
}

SPIKE_HD inline std::int32_t row_frequency(std::int32_t row, std::int32_t n)
{
	return row < (n + 1) / 2 ? row : row - n;
}

SPIKE_HD inline std::int32_t frequency_row(std::int32_t k, std::int32_t n)
{
	return k < 0 ? k + n : k;
}

template <typename T>
SPIKE_HD inline T floor_value(T x)
{
	return std::floor(x);
}

template <typename T>
SPIKE_HD inline T ceil_value(T x)
{
	return std::ceil(x);
}

// exp(-2 pi i g . C / N), with C = (c, c, c), c = N / 2 rounded down.
template <typename T>
SPIKE_HD inline void voxel_phase(
	std::int32_t extent,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z,
	T &re,
	T &im
)
{
	const std::int64_t sum = static_cast<std::int64_t>(g_x) + g_y + g_z;
	if (extent % 2 == 0)
	{
		re = (sum & 1) != 0 ? T(-1) : T(1);
		im = T(0);
		return;
	}
	const std::int64_t c = extent / 2;
	std::int64_t m = (c * sum) % extent;
	if (m < 0)
	{
		m += extent;
	}
	const T argument = T(-2) * static_cast<T>(m) / static_cast<T>(extent);
#ifdef __CUDA_ARCH__
	sincospi(argument, &im, &re);
#else
	const double pi = 3.14159265358979323846;
	re = static_cast<T>(std::cos(pi * static_cast<double>(argument)));
	im = static_cast<T>(std::sin(pi * static_cast<double>(argument)));
#endif
}

// Whether the full-spectrum voxel g is stored as it is (not as the
// conjugate of another), and where.
SPIKE_HD inline bool find_direct_voxel(
	std::int32_t extent,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z,
	std::int64_t &index
)
{
	const auto voxel = rexlib::portable::find_stored_voxel(extent, g_x, g_y, g_z);
	if (!voxel.present || voxel.conjugated)
	{
		return false;
	}
	const std::int64_t half = extent / 2 + 1;
	index = (static_cast<std::int64_t>(voxel.z) * extent + voxel.y) * half + voxel.x;
	return true;
}

// Sum, over every full-spectrum sample of one slice, its contribution to
// the full-spectrum voxel g: the gather that S2, S3 and S3c share. The
// window is evaluated tap by tap as the scatter evaluates it, so a term
// has the same value whichever side computes it. Returns whether a term
// was added.
template <typename T, typename Window>
SPIKE_HD inline bool gather_voxel(
	const slice_geometry<T> &s,
	const Window &window,
	T reach,
	std::int32_t n,
	std::int32_t h,
	const T *values,
	const T *weights,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z,
	bool magnitude,
	T &re,
	T &im,
	T &den
)
{
	const T g[3] = { T(g_x), T(g_y), T(g_z) };
	const T center = s.py[0] * g[0] + s.py[1] * g[1] + s.py[2] * g[2];
	const T spread = s.py_reach * reach;
	const std::int32_t k_limit = n / 2;
	std::int32_t ky_begin = static_cast<std::int32_t>(ceil_value(center - spread));
	std::int32_t ky_end = static_cast<std::int32_t>(floor_value(center + spread));
	ky_begin = ky_begin < -k_limit ? -k_limit : ky_begin;
	ky_end = ky_end > k_limit ? k_limit : ky_end;
	const std::int32_t taps = window.get_tap_count();
	bool added = false;

	for (std::int32_t k_y = ky_begin; k_y <= ky_end; ++k_y)
	{
		// The k_x with |mx_d k_x + my_d k_y - g_d| <= reach on every axis.
		T low = T(-k_limit);
		T high = T(k_limit);
		bool empty = false;
		for (int d = 0; d < 3; ++d)
		{
			const T b = g[d] - s.my[d] * T(k_y);
			if (s.inverse_mx[d] != T(0))
			{
				T a = (b - reach) * s.inverse_mx[d];
				T c = (b + reach) * s.inverse_mx[d];
				if (a > c)
				{
					const T t = a;
					a = c;
					c = t;
				}
				low = a > low ? a : low;
				high = c < high ? c : high;
			}
			else if (b > reach || b < -reach)
			{
				empty = true;
			}
		}
		if (empty || low > high)
		{
			continue;
		}
		const std::int32_t kx_begin = static_cast<std::int32_t>(ceil_value(low));
		const std::int32_t kx_end = static_cast<std::int32_t>(floor_value(high));
		for (std::int32_t k_x = kx_begin; k_x <= kx_end; ++k_x)
		{
			if (rexlib::portable::get_slice_shell(n, k_x, k_y) < 0)
			{
				continue;
			}
			T kappa = T(1);
			bool inside = true;
			for (int d = 0; d < 3; ++d)
			{
				const T position = s.mx[d] * T(k_x) + s.my[d] * T(k_y);
				const auto first = window.get_first_voxel(position);
				const std::int32_t tap = (d == 0 ? g_x : d == 1 ? g_y : g_z) - first;
				if (tap < 0 || tap >= taps)
				{
					inside = false;
					break;
				}
				kappa *= window.get_weight(first, tap, position);
			}
			if (!inside || kappa == T(0))
			{
				continue;
			}
			std::int64_t element;
			T sign;
			if (k_x >= 0)
			{
				element = static_cast<std::int64_t>(frequency_row(k_y, n)) * h + k_x;
				sign = T(1);
			}
			else
			{
				element = static_cast<std::int64_t>(frequency_row(-k_y, n)) * h - k_x;
				sign = T(-1);
			}
			const T v_re = values[2 * element];
			const T v_im = sign * values[2 * element + 1];
			const T w = weights[element];
			// The error scale is the sum of the terms' magnitudes without the
			// window weight: a weight of 1 - f near 0 has an absolute error.
			if (magnitude)
			{
				re += std::sqrt(v_re * v_re + v_im * v_im);
				den += w < T(0) ? -w : w;
			}
			else
			{
				re += kappa * v_re;
				im += kappa * v_im;
				den += kappa * w;
			}
			added = true;
		}
	}
	return added;
}

// Whether a voxel g can receive anything from the slice's plane.
template <typename T>
SPIKE_HD inline bool near_plane(
	const slice_geometry<T> &s,
	T reach,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z
)
{
	const T distance = s.nu[0] * T(g_x) + s.nu[1] * T(g_y) + s.nu[2] * T(g_z);
	const T limit = s.nu_reach * reach;
	return distance <= limit && distance >= -limit;
}

// Whether the slice can reach any voxel of the box [low, high] (in
// frequencies, inclusive).
template <typename T>
SPIKE_HD inline bool slice_meets_box(
	const slice_geometry<T> &s,
	T reach,
	const std::int32_t low[3],
	const std::int32_t high[3]
)
{
	T center_distance = T(0);
	T radius = T(0);
	for (int d = 0; d < 3; ++d)
	{
		const T lo = T(low[d]) - reach;
		const T hi = T(high[d]) + reach;
		if (hi < -s.disc[d] || lo > s.disc[d])
		{
			return false;
		}
		const T center = T(0.5) * (lo + hi);
		const T half = T(0.5) * (hi - lo);
		center_distance += s.nu[d] * center;
		radius += (s.nu[d] < T(0) ? -s.nu[d] : s.nu[d]) * half;
	}
	return center_distance <= radius && center_distance >= -radius;
}

} // namespace spike
