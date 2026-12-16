// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: what every stage and variant shares. Not library code.

#pragma once

#ifdef __CUDACC__
	#define REXLIB_PORTABLE_FUNCTION __host__ __device__
	#define SPIKE_HD __host__ __device__
#else
	#define REXLIB_PORTABLE_FUNCTION
	#define SPIKE_HD
#endif

// The library's own point forms, header only.
#include <rexlib/backends/portable/em/parameters/ctf_optics/contrast_transfer_function_2d.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp>
#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp>
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp>
#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp>
#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp>

#include <cuda_runtime.h>

#include <cmath>
#include <cstdint>

namespace spike
{

// The planes below g_x = 0 a prepared volume holds, as the library's
// volume_texture: REXLIB_CUDA_MAX_WINDOW_TAPS - 1.
constexpr int guard_planes = 7;

// A complex value as two parts, the model half_spectrum_translation takes.
template <typename T>
struct complex_of
{
	using value_type = T;

	T re;
	T im;

	SPIKE_HD complex_of() noexcept : re(0), im(0) {}
	SPIKE_HD complex_of(T real, T imaginary) noexcept
		: re(real), im(imaginary) {}
};

template <typename T>
SPIKE_HD inline complex_of<T> operator*(
	const complex_of<T> &a,
	const complex_of<T> &b
) noexcept
{
	return complex_of<T>(
		a.re * b.re - a.im * b.im,
		a.re * b.im + a.im * b.re
	);
}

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
};

// A scored sample of a slice: its frequency and its shell. A sample that
// pads the list to a whole stride has the shell -1.
struct sample_point
{
	std::int16_t kx;
	std::int16_t ky;
	std::int16_t shell;
	std::int16_t padding;
};

// What the extraction of a slice reads of its transform: the frame and the
// phase of [A | t], as the library's map of a slice.
template <typename T>
struct slice_state
{
	T x_step[3];
	double y_step[3];
	rexlib::portable::half_spectrum_translation<complex_of<T>> phase;
};

// The samples of a stride of the products, and of a chunk: two complex
// samples, four real terms, what a tensor core takes along k at a time.
constexpr int stride_samples = 16;
constexpr int chunk_samples = 2;

template <typename T>
struct alignas(16) vector4
{
	T x;
	T y;
	T z;
	T w;
};

// A case on the device, as kernels receive it. I images, R transforms,
// T shifts, K samples padded to a multiple of stride_samples.
template <typename T>
struct match_case
{
	std::int32_t n;
	std::int32_t extent;
	std::int32_t images;
	std::int32_t transforms;
	std::int32_t shifts;
	std::int32_t sample_count;
	std::int32_t padded_samples;
	std::int32_t last_shell;
	const sample_point *table;
	// Per shell, where its samples start in a shell-sorted table, and one
	// past the last; null for a row-major table.
	const std::int32_t *segments;
	// Per stored row of a row-major table, where its samples start, and
	// its count of samples; null for a shell-sorted table.
	const std::int32_t *row_offsets;

	// Stage E.
	const slice_state<T> *slices;
	cudaTextureObject_t point;
	cudaTextureObject_t linear;
	window_parameters<T> window;
	T *slice_values; // R x Kp x (re, im)

	// Stage Q.
	const T *image_data; // I x n x (n / 2 + 1) x (re, im)
	const rexlib::portable::contrast_transfer_function_2d<T> *transfer; // I
	const T *radial; // n / 2 + 1
	const T *shift_x; // T x (n / 2 + 1) x (re, im)
	const T *shift_y; // T x n x (re, im)
	const rexlib::portable::half_spectrum_translation<complex_of<T>>
		*shift_phase; // T
	T *q; // I x Kp x (re, im): m r c X
	T *q_power; // I x Kp: m r c^2
	T *phases; // T x Kp x (re, im): p_t(k)
	// Q p of every (image, shift), I T x Kp x (re, im), when the case
	// keeps it in scratch; null when a tile builds its rows from q and
	// phases.
	const T *shifted;
	// The fused form's own operands: X, c and m r of each sample, and
	// the sum of m r |X|^2 of each image.
	T *packed_image; // I x Kp x (re, im)
	T *packed_transfer; // I x Kp
	T *packed_weight; // Kp
	double *image_power; // I

	// The hypotheses: the prior of a matching or the weight of a
	// correlation, I x R x T, and the value that skips one.
	const T *marks;
	T skip;
	std::int32_t *flags; // I x R
	std::int32_t *chunk_counts; // I x ceil(R / 64)
	std::int32_t *lists; // I x R
	std::int32_t *counts; // I
	// R: whether an image keeps the transform; null: every one is kept.
	std::int32_t *used;
	// Whether every image takes the list of the first: no hypothesis is
	// skipped.
	std::int32_t shared_lists;
};

// ---------------------------------------------------------------------------
// The volume of a case. Its stored elements are a function of their
// index, so that the host and the device hold the same one without a copy.

SPIKE_HD inline std::uint64_t mix(std::uint64_t z) noexcept
{
	z += 0x9e3779b97f4a7c15ull;
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
	z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
	return z ^ (z >> 31);
}

// A value in [-1, 1) of 24 bits, exact in float.
SPIKE_HD inline double unit_value(std::uint64_t bits) noexcept
{
	return
		(static_cast<double>(bits >> 40) - 8388608.0) * (1.0 / 8388608.0);
}

// The stored element (x, y, z), x in [0, N / 2], y and z in [0, N), of
// the half spectrum, its phase exp(2 pi i g . C / N) folded in.
SPIKE_HD inline void stored_volume_value(
	std::int32_t extent,
	std::int32_t x,
	std::int32_t y,
	std::int32_t z,
	std::uint64_t seed,
	double &real,
	double &imaginary
) noexcept
{
	const auto index =
		(static_cast<std::uint64_t>(z) * extent + y) * (extent / 2 + 1) + x;
	const auto first = mix(seed ^ (index * 0xd1342543de82ef95ull));
	const auto second = mix(first);
	const auto f_y = y > extent / 2 ? y - extent : y;
	const auto f_z = z > extent / 2 ? z - extent : z;
	const auto squared = static_cast<double>(x * x + f_y * f_y + f_z * f_z);
	const auto amplitude = 1.0 / (1.0 + std::sqrt(squared) * 0.125);
	real = unit_value(first) * amplitude;
	imaginary = unit_value(second) * amplitude;
}

// W(g), the prepared volume at the voxel g of the full spectrum: 0 beyond
// N / 2 along an axis.
SPIKE_HD inline void prepared_volume_value(
	std::int32_t extent,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z,
	std::uint64_t seed,
	double &real,
	double &imaginary
) noexcept
{
	real = 0.0;
	imaginary = 0.0;
	const auto voxel =
		rexlib::portable::find_stored_voxel(extent, g_x, g_y, g_z);
	if (voxel.present)
	{
		stored_volume_value(
			extent, voxel.x, voxel.y, voxel.z, seed, real, imaginary
		);
		if (voxel.conjugated)
		{
			imaginary = -imaginary;
		}
	}
}

} // namespace spike
