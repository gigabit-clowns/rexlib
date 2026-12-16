// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike, M1: the blocking of RELION's coarse kernel
// (src/acc/cuda/cuda_kernels/diff2.cuh, cuda_kernel_diff2_coarse) for the
// score of the contract, with its atomicAdd replaced by a reduction in a
// fixed order.
//
// A block owns an image and 16 of its live transforms. It walks the
// samples in passes of a quarter of its threads: every thread projects
// four (sample, transform) pairs into shared memory, then the thread of
// the shift tid % T adds the samples tid / T, tid / T + block / T, ... of
// the pass for the 16 transforms, in registers.

#include "device.cuh"
#include "spike.hpp"

namespace spike
{

namespace
{

constexpr int fused_transforms = 16;
constexpr int fused_fraction = 4;

// Table: the product form with the phases of the shifts read from their
// table; otherwise the difference form with the phase computed per sample.
template <int Kind, int Taps, bool Coarse, bool Table, typename T>
__global__ void fused_kernel(match_case<T> c, T *parts)
{
	extern __shared__ double storage[];
	const auto block = static_cast<int>(blockDim.x);
	const auto pass = block / fused_fraction;
	const auto tid = static_cast<int>(threadIdx.x);
	const auto s_ref_real = reinterpret_cast<T *>(storage);
	const auto s_ref_imag = s_ref_real + pass * fused_transforms;
	const auto s_ref_power = s_ref_imag + pass * fused_transforms;
	const auto s_real = s_ref_power + pass * fused_transforms;
	const auto s_imag = s_real + block;
	const auto s_corr = s_imag + block;
	const auto s_sums = s_corr + block;

	const auto image = static_cast<std::int32_t>(blockIdx.y);
	const auto list = c.shared_lists != 0 ? 0 : image;
	const auto first = static_cast<std::int32_t>(blockIdx.x) * fused_transforms;
	const auto live = c.counts[list] - first;
	if (live <= 0)
	{
		return;
	}
	const auto transforms = c.lists + list * c.transforms + first;
	const auto samples = static_cast<std::size_t>(c.padded_samples);
	const auto shift = tid % c.shifts;
	const auto phase = c.shift_phase[shift];
	const auto phases = c.phases + shift * samples * 2;

	T sums[fused_transforms];
#pragma unroll
	for (int j = 0; j < fused_transforms; ++j)
	{
		sums[j] = T(0);
	}

	for (std::int32_t init = 0; init < c.sample_count; init += pass)
	{
		__syncthreads();

		const auto projected = init + tid / fused_fraction;
		if (projected < c.sample_count)
		{
			const auto point = c.table[projected];
			const auto at = image * samples + projected;
			for (int j = tid % fused_fraction; j < fused_transforms;
				j += fused_fraction)
			{
				complex_of<T> value;
				if (j < live)
				{
					value = sample_slice<Kind, Taps, Coarse, T>(
						c, c.slices[transforms[j]], point.kx, point.ky
					);
				}
				const auto slot = fused_transforms * (tid / fused_fraction) + j;
				if constexpr (Table)
				{
					s_ref_real[slot] = value.re;
					s_ref_imag[slot] = value.im;
					s_ref_power[slot] = c.q_power[at]
						* (value.re * value.re + value.im * value.im);
				}
				else
				{
					const auto transfer = c.packed_transfer[at];
					s_ref_real[slot] = transfer * value.re;
					s_ref_imag[slot] = transfer * value.im;
				}
			}
		}

		if (init % block == 0 && init + tid < c.sample_count)
		{
			const auto at = image * samples + init + tid;
			if constexpr (Table)
			{
				s_real[tid] = c.q[at * 2];
				s_imag[tid] = c.q[at * 2 + 1];
			}
			else
			{
				s_real[tid] = c.packed_image[at * 2];
				s_imag[tid] = c.packed_image[at * 2 + 1];
				s_corr[tid] = c.packed_weight[init + tid];
			}
		}

		__syncthreads();

		if (tid / c.shifts < block / c.shifts)
		{
			for (int i = tid / c.shifts; i < pass; i += block / c.shifts)
			{
				const auto k = init + i;
				if (k >= c.sample_count)
				{
					break;
				}
				const auto mine = i + init % block;
				complex_of<T> factor;
				if constexpr (Table)
				{
					factor = complex_of<T>(phases[k * 2], phases[k * 2 + 1]);
				}
				else
				{
					const auto point = c.table[k];
					factor = phase(point.kx, point.ky);
				}
				const auto moved =
					complex_of<T>(s_real[mine], s_imag[mine]) * factor;
#pragma unroll
				for (int j = 0; j < fused_transforms; ++j)
				{
					const auto slot = fused_transforms * i + j;
					if constexpr (Table)
					{
						sums[j] += T(2)
							* (s_ref_real[slot] * moved.re
								+ s_ref_imag[slot] * moved.im)
							- s_ref_power[slot];
					}
					else
					{
						const auto real = s_ref_real[slot] - moved.re;
						const auto imaginary = s_ref_imag[slot] - moved.im;
						sums[j] +=
							(real * real + imaginary * imaginary) * s_corr[mine];
					}
				}
			}
		}
	}

	// The sums of the threads of a shift, added in the order of the threads.
	const auto image_power = Table ? 0.0 : c.image_power[image];
	for (int j = 0; j < fused_transforms; ++j)
	{
		__syncthreads();
		s_sums[tid] = sums[j];
		__syncthreads();
		if (tid < c.shifts && j < live)
		{
			T sum(0);
			for (int other = tid; other < block; other += c.shifts)
			{
				if (other / c.shifts < block / c.shifts)
				{
					sum += s_sums[other];
				}
			}
			const auto out = parts
				+ (static_cast<std::size_t>(image) * c.transforms
					+ transforms[j]) * c.shifts + tid;
			if constexpr (Table)
			{
				*out = sum;
			}
			else
			{
				*out = static_cast<T>(image_power - static_cast<double>(sum));
			}
		}
	}
}

int get_fused_block(int shifts)
{
	int block = 128;
	while (block < shifts)
	{
		block *= 2;
	}
	return block;
}

template <typename T>
struct fused_launch
{
	const match_case<T> &c;
	bool coarse;
	bool table;
	T *parts;
	cudaStream_t stream;

	template <int Kind, int Taps, bool Coarse>
	void start() const
	{
		const auto block = get_fused_block(c.shifts);
		const dim3 grid(
			static_cast<unsigned>(
				(c.transforms + fused_transforms - 1) / fused_transforms
			),
			static_cast<unsigned>(c.images)
		);
		const auto bytes = static_cast<std::size_t>(
			3 * (block / fused_fraction) * fused_transforms + 4 * block
		) * sizeof(T);
		if (table)
		{
			fused_kernel<Kind, Taps, Coarse, true, T><<<
				grid, static_cast<unsigned>(block), bytes, stream
			>>>(c, parts);
		}
		else
		{
			fused_kernel<Kind, Taps, Coarse, false, T><<<
				grid, static_cast<unsigned>(block), bytes, stream
			>>>(c, parts);
		}
	}

	template <int Kind, int Taps>
	void run() const
	{
		if constexpr (Kind == window_linear)
		{
			if (coarse)
			{
				start<Kind, Taps, true>();
				return;
			}
		}
		start<Kind, Taps, false>();
	}
};

} // namespace

template <typename T>
bool launch_fused(
	const match_case<T> &c,
	int kind,
	bool coarse,
	bool table,
	T *parts,
	cudaStream_t stream
)
{
	const auto block = get_fused_block(c.shifts);
	if (block * sizeof(T) > 512 * sizeof(float))
	{
		return false;
	}
	for_window(c, kind, fused_launch<T>{ c, coarse, table, parts, stream });
	SPIKE_CHECK(cudaGetLastError());
	return true;
}

template bool launch_fused<float>(
	const match_case<float> &, int, bool, bool, float *, cudaStream_t);
template bool launch_fused<double>(
	const match_case<double> &, int, bool, bool, double *, cudaStream_t);

} // namespace spike
