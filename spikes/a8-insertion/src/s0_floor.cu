// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike, S0: the floor. Each block streams one prepared slice and
// computes where each sample lands, and writes nothing per voxel.

#include "spike.hpp"

namespace spike
{

namespace
{

template <typename T>
__global__ void floor_kernel(const insertion_case<T> c)
{
	const int slice = blockIdx.x;
	const slice_geometry<T> s = c.geometry[slice];
	if (!s.active)
	{
		return;
	}
	const std::int64_t base = static_cast<std::int64_t>(slice) * c.n * c.h;
	T sum = T(0);
	for (int element = threadIdx.x; element < c.n * c.h; element += blockDim.x)
	{
		const int row = element / c.h;
		const int k_x = element % c.h;
		const int k_y = row_frequency(row, c.n);
		if (rexlib::portable::get_slice_shell(c.n, k_x, k_y) < 0)
		{
			continue;
		}
		const T v_re = c.values[2 * (base + element)];
		const T v_im = c.values[2 * (base + element) + 1];
		const T w = c.weights[base + element];
		for (int d = 0; d < 3; ++d)
		{
			const T position = s.mx[d] * T(k_x) + s.my[d] * T(k_y);
			sum += position * (v_re + v_im + w);
		}
	}
	// Keeps the loads alive; never true for these inputs.
	if (sum == T(-1.25e30))
	{
		c.denominator[0] = sum;
	}
}

} // namespace

template <typename T>
void launch_s0(const insertion_case<T> &c, cudaStream_t stream)
{
	floor_kernel<T><<<c.accumulators * c.slices, 256, 0, stream>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

template void launch_s0<float>(const insertion_case<float> &, cudaStream_t);
template void launch_s0<double>(const insertion_case<double> &, cudaStream_t);

} // namespace spike
