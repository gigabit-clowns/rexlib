// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike: the prepared-slice stage. A thread per stored element of a
// transform's slice sums its images and shifts in a fixed order, folding in
// the phase, the weight and the radial weight. This is the CPU's
// summed_slice.

#include "spike.hpp"

namespace spike
{

namespace
{

template <typename T>
__global__ void prepare_kernel(const prepare_case<T> c)
{
	const int transform = blockIdx.y;
	const int element = blockIdx.x * blockDim.x + threadIdx.x;
	if (element >= c.n * c.h)
	{
		return;
	}
	const int row = element / c.h;
	const int k_x = element % c.h;
	const int k_y = row_frequency(row, c.n);
	const std::int64_t at = static_cast<std::int64_t>(transform) * c.n * c.h + element;
	const int shell = rexlib::portable::get_slice_shell(c.n, k_x, k_y);
	if (shell < 0 || c.radial[shell] == T(0))
	{
		c.values[2 * at] = T(0);
		c.values[2 * at + 1] = T(0);
		c.weights[at] = T(0);
		return;
	}
	const T radial = c.radial[shell];
	const int center = c.n / 2;
	T re = T(0);
	T im = T(0);
	T weight = T(0);
	for (int i = 0; i < c.images; ++i)
	{
		const std::int64_t image = (static_cast<std::int64_t>(transform) * c.images + i)
			* c.n * c.h + element;
		const T x_re = c.images_data[2 * image];
		const T x_im = c.images_data[2 * image + 1];
		for (int t = 0; t < c.shifts; ++t)
		{
			const std::int64_t j = (static_cast<std::int64_t>(transform) * c.images + i)
				* c.shifts + t;
			const T w = c.weight_data[j];
			if (w == T(0))
			{
				continue;
			}
			// k . u / n reduced modulo 1 exactly in its integer part, so the
			// argument stays small: u = c + t2 + s.
			const T u_x = c.translations[2 * transform] + c.shift_data[2 * j];
			const T u_y = c.translations[2 * transform + 1] + c.shift_data[2 * j + 1];
			const T f_x = floor(u_x);
			const T f_y = floor(u_y);
			const long long integer = (static_cast<long long>(k_x) * (center + static_cast<long long>(f_x))
				+ static_cast<long long>(k_y) * (center + static_cast<long long>(f_y))) % c.n;
			const T argument = T(2) * (static_cast<T>(integer)
				+ T(k_x) * (u_x - f_x) + T(k_y) * (u_y - f_y)) / T(c.n);
			T s;
			T co;
			sincospi(argument, &s, &co);
			const T scale = w * radial;
			re += scale * (x_re * co - x_im * s);
			im += scale * (x_re * s + x_im * co);
			weight += scale;
		}
	}
	c.values[2 * at] = re;
	c.values[2 * at + 1] = im;
	c.weights[at] = weight;
}

} // namespace

template <typename T>
void launch_prepare(const prepare_case<T> &c, cudaStream_t stream)
{
	const int threads = 256;
	const dim3 grid((c.n * c.h + threads - 1) / threads, c.transforms);
	prepare_kernel<T><<<grid, threads, 0, stream>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

template void launch_prepare<float>(const prepare_case<float> &, cudaStream_t);
template void launch_prepare<double>(const prepare_case<double> &, cudaStream_t);

} // namespace spike
