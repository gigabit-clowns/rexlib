// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike, S2: xmipp's gather (reconstruction_cuda/
// cuda_gpu_reconstruct_fourier.cpp, Strelák et al. 2019). Per slice, a 2D
// grid of 16 x 16 blocks over the plane of the volume normal to the
// slice's dominant axis; a thread walks its column between the two planes
// that bound the slice's slab, gathers every sample that reaches each voxel,
// and adds the sum with one atomicAdd per voxel per slice. The window table
// is in shared memory, as xmipp keeps its blob table.

#include "spike.hpp"

namespace spike
{

namespace
{

constexpr int block_edge = 16;

template <int Kind, typename T>
__global__ void column_kernel(const insertion_case<T> c)
{
	extern __shared__ unsigned char shared_bytes[];
	T *table = reinterpret_cast<T *>(shared_bytes);
	if (Kind == window_kaiser_bessel)
	{
		for (int i = threadIdx.y * blockDim.x + threadIdx.x; i < c.window.step_count + 3;
			i += blockDim.x * blockDim.y)
		{
			table[i] = c.window.table[i];
		}
		__syncthreads();
	}
	const auto window = window_of<Kind, T>::make(c.window, table);

	const int slice = blockIdx.z;
	const int accumulator = slice / c.slices;
	const slice_geometry<T> s = c.geometry[slice];
	if (!s.active)
	{
		return;
	}
	const int half = c.extent / 2;
	const int lowest_x = c.extent % 2 == 0 ? -half : 0;
	const int axis_d = s.dominant;
	const int axis_u = axis_d == 0 ? 1 : 0;
	const int axis_v = axis_d == 2 ? 1 : 2;
	const int f_u = -half + static_cast<int>(blockIdx.x) * block_edge + static_cast<int>(threadIdx.x);
	const int f_v = -half + static_cast<int>(blockIdx.y) * block_edge + static_cast<int>(threadIdx.y);
	if (f_u > half || f_v > half)
	{
		return;
	}
	const T reach = c.window.reach;
	// Outside the slice's disc, or a column at an x that is not stored.
	if (T(f_u) > s.disc[axis_u] + reach || T(f_u) < -s.disc[axis_u] - reach ||
		T(f_v) > s.disc[axis_v] + reach || T(f_v) < -s.disc[axis_v] - reach)
	{
		return;
	}
	if ((axis_u == 0 && f_u < 0 && f_u != lowest_x) || (axis_v == 0 && f_v < 0 && f_v != lowest_x))
	{
		return;
	}
	// The slab: the voxels of the column within reach of the plane.
	const T nu_d = s.nu[axis_d];
	const T center = -(s.nu[axis_u] * T(f_u) + s.nu[axis_v] * T(f_v)) / nu_d;
	const T thickness = s.nu_reach * reach / (nu_d < T(0) ? -nu_d : nu_d);
	int begin = static_cast<int>(ceil(center - thickness));
	int end = static_cast<int>(floor(center + thickness));
	begin = begin < -half ? -half : begin;
	end = end > half ? half : end;

	const std::int64_t base = static_cast<std::int64_t>(slice) * c.n * c.h;
	const T *values = c.values + 2 * base;
	const T *weights = c.weights + base;
	T *numerator = c.numerator + 2 * accumulator * volume_size(c.extent);
	T *denominator = c.denominator + accumulator * volume_size(c.extent);

	for (int f_d = begin; f_d <= end; ++f_d)
	{
		int g[3];
		g[axis_d] = f_d;
		g[axis_u] = f_u;
		g[axis_v] = f_v;
		if (g[0] < 0 && g[0] != lowest_x)
		{
			continue;
		}
		T re = T(0);
		T im = T(0);
		T den = T(0);
		if (!gather_voxel(s, window, reach, c.n, c.h, values, weights,
			g[0], g[1], g[2], false, re, im, den))
		{
			continue;
		}
		std::int64_t index;
		if (!find_direct_voxel(c.extent, g[0], g[1], g[2], index))
		{
			continue;
		}
		T p_re;
		T p_im;
		voxel_phase<T>(c.extent, g[0], g[1], g[2], p_re, p_im);
		atomicAdd(&numerator[2 * index], p_re * re - p_im * im);
		atomicAdd(&numerator[2 * index + 1], p_re * im + p_im * re);
		atomicAdd(&denominator[index], den);
	}
}

} // namespace

template <typename T>
void launch_s2(const insertion_case<T> &c, cudaStream_t stream)
{
	const int columns = (c.extent / 2) * 2 + 1;
	const dim3 grid(
		(columns + block_edge - 1) / block_edge,
		(columns + block_edge - 1) / block_edge,
		c.accumulators * c.slices
	);
	const dim3 block(block_edge, block_edge);
	const std::size_t shared = c.kind == window_kaiser_bessel
		? sizeof(T) * (c.window.step_count + 3) : 0;
	switch (c.kind)
	{
	case window_box:
		column_kernel<window_box, T><<<grid, block, 0, stream>>>(c);
		break;
	case window_linear:
		column_kernel<window_linear, T><<<grid, block, 0, stream>>>(c);
		break;
	default:
		column_kernel<window_kaiser_bessel, T><<<grid, block, shared, stream>>>(c);
		break;
	}
	SPIKE_CHECK(cudaGetLastError());
}

template void launch_s2<float>(const insertion_case<float> &, cudaStream_t);
template void launch_s2<double>(const insertion_case<double> &, cudaStream_t);

} // namespace spike
