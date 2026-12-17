// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_window_arguments.hpp"
#include "volume_texture.hpp"

#include "../../../config.hpp"
#include "../../../numerical/element_types.hpp"

#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/parameters/gridding_profile.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

#include <cuda_runtime.h>

/**
 * @file
 * @brief How a kernel reads a sample of a slice from a prepared volume: the
 * recipe that extract_slices and the matchings share, so that they read the
 * same value.
 *
 * Device code: only a file that nvcc compiles includes it.
 */

namespace rexlib
{
namespace cuda
{

/// The coordinate of a sample along an axis, as the CPU computes it: the
/// row's base and the column's step in T, the product and the sum each
/// rounded, never contracted.
__device__ inline float add_rounded_product(
	float base,
	float k,
	float step
) noexcept
{
	return __fadd_rn(base, __fmul_rn(k, step));
}

__device__ inline double add_rounded_product(
	double base,
	double k,
	double step
) noexcept
{
	return __dadd_rn(base, __dmul_rn(k, step));
}

/// The element of a prepared volume at the voxel g, offset into its array.
__device__ inline device_complex<float> fetch_voxel(
	cudaTextureObject_t texture,
	float x,
	float y,
	float z,
	float /*tag*/
) noexcept
{
	const auto value = tex3D<float2>(texture, x, y, z);
	return device_complex<float>(value.x, value.y);
}

__device__ inline device_complex<double> fetch_voxel(
	cudaTextureObject_t texture,
	float x,
	float y,
	float z,
	double /*tag*/
) noexcept
{
	const auto value = tex3D<int4>(texture, x, y, z);
	return device_complex<double>(
		__hiloint2double(value.y, value.x),
		__hiloint2double(value.w, value.z)
	);
}

/**
 * Sums the voxels around K of a prepared volume, each read by a point fetch
 * and weighted by the window.
 *
 * The array holds the planes g_x >= -G as they are, so a sample with a
 * voxel at g_x >= 0 reads them all where they are. One whose voxels all lie
 * below 0 is mirrored: it reads -g and conjugates, except that the voxel
 * g_x = -N / 2 of an even N is the stored plane N / 2 at its own (g_y, g_z),
 * not conjugated.
 */
template <std::int32_t Taps, typename T, typename Window>
__device__ inline device_complex<T> window_gather(
	cudaTextureObject_t texture,
	const Window &window,
	const T (&K)[3],
	std::int32_t extent
) noexcept
{
	// The tap count is a constant, so that the weights of x and y stay in
	// registers: indexed at run time they would go to the stack. Those of z
	// are worked out in its loop.
	constexpr auto taps = Taps;
	const auto half = extent / 2;
	std::int32_t first[3];
	T weights[2][taps];
#pragma unroll
	for (int axis = 0; axis < 3; ++axis)
	{
		first[axis] = window.get_first_voxel(K[axis]);
	}
#pragma unroll
	for (int axis = 0; axis < 2; ++axis)
	{
#pragma unroll
		for (std::int32_t tap = 0; tap < taps; ++tap)
		{
			weights[axis][tap] = window.get_weight(first[axis], tap, K[axis]);
		}
	}

	const auto mirrored = first[0] + taps - 1 < 0;
	const auto sign = mirrored ? -1 : 1;
	const auto fold = mirrored && extent % 2 == 0;
	const auto guard = static_cast<float>(volume_texture::guard_planes);
	const auto centre = static_cast<float>(half);
	T real(0);
	T imaginary(0);
	// Unrolled in full, a wide window takes so many registers that fewer
	// threads run: z is unrolled only for the box and the triangle.
	constexpr int z_unroll = taps <= 2 ? taps : 1;
#pragma unroll (z_unroll)
	for (std::int32_t tz = 0; tz < taps; ++tz)
	{
		const auto g_z = sign * (first[2] + tz);
		const auto z_weight = window.get_weight(first[2], tz, K[2]);
#pragma unroll
		for (std::int32_t ty = 0; ty < taps; ++ty)
		{
			const auto g_y = sign * (first[1] + ty);
			const auto row_weight = z_weight * weights[1][ty];
#pragma unroll
			for (std::int32_t tx = 0; tx < taps; ++tx)
			{
				const auto g_x = sign * (first[0] + tx);
				// The voxel -N / 2 of a mirrored sample reads (N / 2, g_y,
				// g_z), unconjugated: conjugated twice, at (-y, -z) of the
				// mirror.
				const auto flip = fold && g_x == half;
				auto value = fetch_voxel(
					texture,
					static_cast<float>(g_x) + guard + 0.5F,
					static_cast<float>(flip ? -g_y : g_y) + centre + 0.5F,
					static_cast<float>(flip ? -g_z : g_z) + centre + 0.5F,
					T()
				);
				const auto weight = row_weight * weights[0][tx];
				real += weight * value.real();
				imaginary += weight * (flip ? -value.imag() : value.imag());
			}
		}
	}

	return device_complex<T>(real, mirrored ? -imaginary : imaginary);
}

/**
 * Reads a prepared volume of complex64 around K with the weights of the
 * linear window that the hardware applies in one linear fetch, each
 * within 2^-7 of its own on a device that passed coarse_weight_probe.
 *
 * A sample is mirrored as window_gather mirrors it. A mirrored sample of an
 * even N with a voxel at g_x = -N / 2 reads that voxel unconjugated, which
 * one fetch at -K cannot do, so it takes window_gather's loop.
 */
__device__ inline device_complex<float> coarse_window_gather(
	cudaTextureObject_t point,
	cudaTextureObject_t linear,
	const portable::triangle_window &window,
	const float (&K)[3],
	std::int32_t extent
) noexcept
{
	const auto half = extent / 2;
	const auto first = window.get_first_voxel(K[0]);
	const auto mirrored = first + 1 < 0;
	if (mirrored && extent % 2 == 0 && (first == -half || first == -half - 1))
	{
		return window_gather<2>(point, window, K, extent);
	}

	// Each coordinate rounds once, by the sum, as coarse_weight_probe
	// allows for: the texel of voxel g is centred on g + offset + 1/2.
	const auto sign = mirrored ? -1.0F : 1.0F;
	const auto x_offset =
		static_cast<float>(volume_texture::guard_planes) + 0.5F;
	const auto yz_offset = static_cast<float>(half) + 0.5F;
	const auto value = tex3D<float2>(
		linear,
		__fadd_rn(sign * K[0], x_offset),
		__fadd_rn(sign * K[1], yz_offset),
		__fadd_rn(sign * K[2], yz_offset)
	);
	return device_complex<float>(value.x, mirrored ? -value.y : value.y);
}

/// complex128 has no linear texture: it weighs exactly.
template <typename Window>
__device__ inline device_complex<double> coarse_window_gather(
	cudaTextureObject_t point,
	cudaTextureObject_t /*linear*/,
	const Window &window,
	const double (&K)[3],
	std::int32_t extent
) noexcept
{
	return window_gather<2>(point, window, K, extent);
}

/// The window of a kind with a tap count, made from the arguments.
template <typename T, em::gridding_profile Profile, std::int32_t Taps>
struct slice_window_of;

template <typename T>
struct slice_window_of<T, em::gridding_profile::box, 1>
{
	using type = portable::box_window;

	__device__ static type make(const slice_window_arguments&) noexcept
	{
		return type();
	}
};

template <typename T>
struct slice_window_of<T, em::gridding_profile::triangle, 2>
{
	using type = portable::triangle_window;

	__device__ static type make(const slice_window_arguments&) noexcept
	{
		return type();
	}
};

template <typename T, std::int32_t Taps>
struct slice_window_of<T, em::gridding_profile::kaiser_bessel, Taps>
{
	using type = portable::kaiser_bessel_window<T>;

	__device__ static type make(
		const slice_window_arguments &arguments
	) noexcept
	{
		return type(
			static_cast<const T*>(arguments.window_table),
			arguments.step_count,
			static_cast<T>(arguments.scale),
			static_cast<T>(arguments.half_width),
			Taps
		);
	}
};

/**
 * What a slice reads of its volume: the textures and the frame of its
 * transform.
 */
template <typename T>
struct slice_volume_frame
{
	/// The point texture of the volume.
	cudaTextureObject_t volume;
	/// The linear texture of the volume, read with coarse weights.
	cudaTextureObject_t linear;
	/// The step of the volume frequency per column, in T.
	T x_step[3];
	/// The step of the volume frequency per row.
	double y_step[3];
};

/**
 * Makes what a slice reads of its volume.
 *
 * @param textures The textures of the volume: the point one, then the
 * linear one.
 * @param coarse Whether the slice is read with coarse weights.
 * @param x_row The first row of the rotation of the transform.
 * @param y_row Its second row.
 * @param volume_extent The extent N of the volume.
 * @param slice_extent The extent n of the slice.
 */
template <typename T>
__device__ inline slice_volume_frame<T> make_slice_volume_frame(
	const cudaTextureObject_t *textures,
	bool coarse,
	const std::array<double, 3> &x_row,
	const std::array<double, 3> &y_row,
	std::int32_t volume_extent,
	std::int32_t slice_extent
) noexcept
{
	const portable::slice_frame frame(
		x_row,
		y_row,
		static_cast<double>(volume_extent) / static_cast<double>(slice_extent)
	);

	slice_volume_frame<T> result;
	result.volume = textures[0];
	result.linear = coarse ? textures[1] : cudaTextureObject_t();
	for (std::size_t axis = 0; axis < 3; ++axis)
	{
		result.x_step[axis] = static_cast<T>(frame.get_x_step()[axis]);
		result.y_step[axis] = frame.get_y_step()[axis];
	}
	return result;
}

/**
 * Reads the volume at the frequency K of the slice frequency k, with a
 * window of a kind and a tap count, and for the linear window coarse
 * weights if asked.
 *
 * K is worked out as the CPU does: the row's base in double and rounded to
 * T, the column's step in T, the product and the sum each rounded.
 */
template <
	typename T,
	em::gridding_profile Profile,
	std::int32_t Taps,
	bool Coarse
>
__device__ inline device_complex<T> sample_slice_volume(
	const slice_window_arguments &arguments,
	const slice_volume_frame<T> &frame,
	std::int32_t volume_extent,
	std::int32_t k_x,
	std::int32_t k_y
) noexcept
{
	const auto window = slice_window_of<T, Profile, Taps>::make(arguments);
	// Beyond this a sample has no voxel within N / 2, which also keeps the
	// voxel indices far from overflowing.
	const auto reach = static_cast<T>(
		volume_extent / 2 + static_cast<int>(REXLIB_CUDA_MAX_WINDOW_TAPS)
	);
	T K[3];
	for (int axis = 0; axis < 3; ++axis)
	{
		const auto base = static_cast<T>(
			static_cast<double>(k_y) * frame.y_step[axis]
		);
		K[axis] = add_rounded_product(
			base,
			static_cast<T>(k_x),
			frame.x_step[axis]
		);
		if (K[axis] > reach || K[axis] < -reach)
		{
			return device_complex<T>(0, 0);
		}
	}
	if constexpr (Coarse)
	{
		return coarse_window_gather(
			frame.volume,
			frame.linear,
			window,
			K,
			volume_extent
		);
	}
	else
	{
		return window_gather<Taps>(frame.volume, window, K, volume_extent);
	}
}

} // namespace cuda
} // namespace rexlib
