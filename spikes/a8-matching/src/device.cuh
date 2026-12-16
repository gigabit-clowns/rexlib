// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: the sample of a slice on the device, as the library's
// extraction computes it (plugins/cuda/src/em/skeletons/central_slice/
// slice_extraction_launch_table.cu). Not library code.

#pragma once

#include "common.cuh"

namespace spike
{

template <int Kind, typename T>
struct window_of;

template <typename T>
struct window_of<window_box, T>
{
	using type = rexlib::portable::box_window;
	__device__ static type make(const window_parameters<T> &)
	{
		return type{};
	}
};

template <typename T>
struct window_of<window_linear, T>
{
	using type = rexlib::portable::triangle_window;
	__device__ static type make(const window_parameters<T> &)
	{
		return type{};
	}
};

template <typename T>
struct window_of<window_kaiser_bessel, T>
{
	using type = rexlib::portable::kaiser_bessel_window<T>;
	__device__ static type make(const window_parameters<T> &p)
	{
		return type(p.table, p.step_count, p.scale, p.half_width, p.tap_count);
	}
};

// The coordinate of a sample along an axis, as the CPU computes it: the
// product and the sum each rounded, never contracted.
__device__ inline float add_product(float base, float k, float step) noexcept
{
	return __fadd_rn(base, __fmul_rn(k, step));
}

__device__ inline double add_product(
	double base,
	double k,
	double step
) noexcept
{
	return __dadd_rn(base, __dmul_rn(k, step));
}

__device__ inline complex_of<float> fetch(
	cudaTextureObject_t texture,
	float x,
	float y,
	float z,
	float /*tag*/
) noexcept
{
	const auto value = tex3D<float2>(texture, x, y, z);
	return complex_of<float>(value.x, value.y);
}

__device__ inline complex_of<double> fetch(
	cudaTextureObject_t texture,
	float x,
	float y,
	float z,
	double /*tag*/
) noexcept
{
	const auto value = tex3D<int4>(texture, x, y, z);
	return complex_of<double>(
		__hiloint2double(value.y, value.x),
		__hiloint2double(value.w, value.z)
	);
}

// Sums the voxels around K of a prepared volume, each read by a point
// fetch and weighted by the window. A sample whose voxels all lie below
// g_x = 0 reads -g and conjugates, except that the voxel g_x = -N / 2 of an
// even N is the stored plane N / 2 at its own (g_y, g_z), not conjugated.
template <std::int32_t Taps, typename T, typename Window>
__device__ inline complex_of<T> gather(
	cudaTextureObject_t texture,
	const Window &window,
	const T (&K)[3],
	std::int32_t extent
) noexcept
{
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
	const auto guard = static_cast<float>(guard_planes);
	const auto centre = static_cast<float>(half);
	T real(0);
	T imaginary(0);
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
				const auto flip = fold && g_x == half;
				const auto value = fetch(
					texture,
					static_cast<float>(g_x) + guard + 0.5F,
					static_cast<float>(flip ? -g_y : g_y) + centre + 0.5F,
					static_cast<float>(flip ? -g_z : g_z) + centre + 0.5F,
					T()
				);
				const auto weight = row_weight * weights[0][tx];
				real += weight * value.re;
				imaginary += weight * (flip ? -value.im : value.im);
			}
		}
	}

	return complex_of<T>(real, mirrored ? -imaginary : imaginary);
}

// The linear window with the weights the hardware applies in one linear
// fetch (weight_precision::coarse), complex64 only.
__device__ inline complex_of<float> coarse_gather(
	cudaTextureObject_t point,
	cudaTextureObject_t linear,
	const rexlib::portable::triangle_window &window,
	const float (&K)[3],
	std::int32_t extent
) noexcept
{
	const auto half = extent / 2;
	const auto first = window.get_first_voxel(K[0]);
	const auto mirrored = first + 1 < 0;
	if (mirrored && extent % 2 == 0 && (first == -half || first == -half - 1))
	{
		return gather<2>(point, window, K, extent);
	}

	const auto sign = mirrored ? -1.0F : 1.0F;
	const auto x_offset = static_cast<float>(guard_planes) + 0.5F;
	const auto yz_offset = static_cast<float>(half) + 0.5F;
	const auto value = tex3D<float2>(
		linear,
		__fadd_rn(sign * K[0], x_offset),
		__fadd_rn(sign * K[1], yz_offset),
		__fadd_rn(sign * K[2], yz_offset)
	);
	return complex_of<float>(value.x, mirrored ? -value.y : value.y);
}

template <typename Window>
__device__ inline complex_of<double> coarse_gather(
	cudaTextureObject_t point,
	cudaTextureObject_t /*linear*/,
	const Window &window,
	const double (&K)[3],
	std::int32_t extent
) noexcept
{
	return gather<2>(point, window, K, extent);
}

// S(k) of a slice: the phase of its transform times the voxels around
// K = (N / n) transpose(A2) k, with a radial weight of 1.
template <int Kind, int Taps, bool Coarse, typename T>
__device__ inline complex_of<T> sample_slice(
	const match_case<T> &c,
	const slice_state<T> &state,
	std::int32_t k_x,
	std::int32_t k_y
) noexcept
{
	T K[3];
#pragma unroll
	for (int axis = 0; axis < 3; ++axis)
	{
		const auto base = static_cast<T>(
			static_cast<double>(k_y) * state.y_step[axis]
		);
		K[axis] = add_product(base, static_cast<T>(k_x), state.x_step[axis]);
	}
	const auto window = window_of<Kind, T>::make(c.window);
	complex_of<T> value;
	if constexpr (Coarse)
	{
		value = coarse_gather(c.point, c.linear, window, K, c.extent);
	}
	else
	{
		value = gather<Taps>(c.point, window, K, c.extent);
	}
	return state.phase(k_x, k_y) * value;
}

// Calls launch<Kind, Taps>() for the window of a case.
template <typename T, typename Launch>
void for_window(const match_case<T> &c, int kind, Launch &&launch)
{
	if (kind == window_box)
	{
		launch.template run<window_box, 1>();
	}
	else if (kind == window_linear)
	{
		launch.template run<window_linear, 2>();
	}
	else if (c.window.tap_count == 3)
	{
		launch.template run<window_kaiser_bessel, 3>();
	}
	else
	{
		launch.template run<window_kaiser_bessel, 4>();
	}
}

} // namespace spike
