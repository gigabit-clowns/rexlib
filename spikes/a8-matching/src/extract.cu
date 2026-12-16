// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike, stage E: the slices of the transforms, packed.

#include "device.cuh"
#include "spike.hpp"

namespace spike
{

namespace
{

// A thread per (transform, sample), of the transforms that an image keeps.
template <int Kind, int Taps, bool Coarse, typename T>
__global__ void extract_kernel(match_case<T> c)
{
	const auto r = blockIdx.y;
	const auto k = blockIdx.x * blockDim.x + threadIdx.x;
	const bool kept = c.used == nullptr || c.used[r] != 0;
	if (kept && k < static_cast<unsigned>(c.padded_samples))
	{
		const auto point = c.table[k];
		complex_of<T> value;
		if (point.shell >= 0)
		{
			value = sample_slice<Kind, Taps, Coarse, T>(
				c, c.slices[r], point.kx, point.ky
			);
		}
		const auto out = c.slice_values
			+ (static_cast<std::size_t>(r) * c.padded_samples + k) * 2;
		out[0] = value.re;
		out[1] = value.im;
	}
}

template <typename T>
struct extract_launch
{
	const match_case<T> &c;
	bool coarse;
	cudaStream_t stream;

	template <int Kind, int Taps>
	void run() const
	{
		const dim3 grid(
			static_cast<unsigned>((c.padded_samples + 255) / 256),
			static_cast<unsigned>(c.transforms)
		);
		if constexpr (Kind == window_linear)
		{
			if (coarse)
			{
				extract_kernel<Kind, Taps, true, T><<<grid, 256, 0, stream>>>(c);
				return;
			}
		}
		extract_kernel<Kind, Taps, false, T><<<grid, 256, 0, stream>>>(c);
	}
};

} // namespace

template <typename T>
void launch_extract(
	const match_case<T> &c,
	int kind,
	bool coarse,
	cudaStream_t stream
)
{
	for_window(c, kind, extract_launch<T>{ c, coarse, stream });
	SPIKE_CHECK(cudaGetLastError());
}

template void launch_extract<float>(
	const match_case<float> &, int, bool, cudaStream_t);
template void launch_extract<double>(
	const match_case<double> &, int, bool, cudaStream_t);

} // namespace spike
