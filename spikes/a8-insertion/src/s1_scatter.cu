// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike, S1: RELION's scatter (src/acc/cuda/cuda_kernels/BP.cuh,
// cuda_kernel_backproject3D). A block per slice, a thread per sample, and
// an atomicAdd of the real part, the imaginary part and the weight on every
// voxel the window reaches. Native float and double atomics.
//
// Unlike RELION, a sample is not mirrored into the stored half: the
// contract defines the sums at every voxel of the x = 0 plane, so each
// full-spectrum sample (k, and -k for k_x > 0) is spread, and the voxels
// that are not stored as themselves are skipped.

#include "spike.hpp"

namespace spike
{

namespace
{

template <int Kind, typename T>
__global__ void scatter_kernel(const insertion_case<T> c)
{
	using traits = window_of<Kind, T>;
	const auto window = traits::make(c.window, c.window.table);
	const int taps = window.get_tap_count();
	const int slice = blockIdx.x;
	const int accumulator = slice / c.slices;
	const slice_geometry<T> s = c.geometry[slice];
	if (!s.active)
	{
		return;
	}
	const std::int64_t base = static_cast<std::int64_t>(slice) * c.n * c.h;
	T *numerator = c.numerator + 2 * accumulator * volume_size(c.extent);
	T *denominator = c.denominator + accumulator * volume_size(c.extent);

	for (int element = threadIdx.x; element < c.n * c.h; element += blockDim.x)
	{
		const int row = element / c.h;
		const int k_x = element % c.h;
		const int k_y = row_frequency(row, c.n);
		if (rexlib::portable::get_slice_shell(c.n, k_x, k_y) < 0)
		{
			continue;
		}
		const T w = c.weights[base + element];
		if (w == T(0))
		{
			continue;
		}
		const T value_re = c.values[2 * (base + element)];
		const T value_im = c.values[2 * (base + element) + 1];
		// An element with k_x > 0 also stands for -k, with the conjugate. Each
		// of the two is spread in its own pass, its taps at g_x < 0 skipped
		// before any work: about 20% faster on the A500 than one evaluation
		// of the window sending each tap to g and to -g.
		for (int mirror = 0; mirror < (k_x > 0 ? 2 : 1); ++mirror)
		{
			const T sign = mirror ? T(-1) : T(1);
			const T v_re = value_re;
			const T v_im = sign * value_im;
			T position[3];
			int first[3];
			T weight[3][traits::max_taps];
			for (int d = 0; d < 3; ++d)
			{
				position[d] = s.mx[d] * (sign * T(k_x)) + s.my[d] * (sign * T(k_y));
				first[d] = window.get_first_voxel(position[d]);
				for (int t = 0; t < taps; ++t)
				{
					weight[d][t] = window.get_weight(first[d], t, position[d]);
				}
			}
			// Taps with g_x < 0 are stored only at x = -N / 2 of an even N.
			const int lowest_x = c.extent % 2 == 0 ? -(c.extent / 2) : 0;
			for (int tz = 0; tz < taps; ++tz)
			{
				for (int ty = 0; ty < taps; ++ty)
				{
					for (int tx = 0; tx < taps; ++tx)
					{
						const int g_x = first[0] + tx;
						if (g_x < 0 && g_x != lowest_x)
						{
							continue;
						}
						const T kappa = weight[0][tx] * weight[1][ty] * weight[2][tz];
						if (kappa == T(0))
						{
							continue;
						}
						std::int64_t index;
						if (!find_direct_voxel(c.extent, g_x, first[1] + ty, first[2] + tz, index))
						{
							continue;
						}
						T p_re;
						T p_im;
						voxel_phase<T>(c.extent, g_x, first[1] + ty, first[2] + tz, p_re, p_im);
						atomicAdd(&numerator[2 * index], kappa * (p_re * v_re - p_im * v_im));
						atomicAdd(&numerator[2 * index + 1], kappa * (p_re * v_im + p_im * v_re));
						atomicAdd(&denominator[index], kappa * w);
					}
				}
			}
		}
	}
}

} // namespace

template <typename T>
void launch_s1(const insertion_case<T> &c, cudaStream_t stream)
{
	const int blocks = c.accumulators * c.slices;
	switch (c.kind)
	{
	case window_box:
		scatter_kernel<window_box, T><<<blocks, 256, 0, stream>>>(c);
		break;
	case window_linear:
		scatter_kernel<window_linear, T><<<blocks, 256, 0, stream>>>(c);
		break;
	default:
		scatter_kernel<window_kaiser_bessel, T><<<blocks, 256, 0, stream>>>(c);
		break;
	}
	SPIKE_CHECK(cudaGetLastError());
}

template void launch_s1<float>(const insertion_case<float> &, cudaStream_t);
template void launch_s1<double>(const insertion_case<double> &, cudaStream_t);

} // namespace spike
