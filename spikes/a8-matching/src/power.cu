// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: the power terms of the two-stage variants, the fold of
// the parts into the posterior, and the floor M0.

#include "spike.hpp"

namespace spike
{

namespace
{

constexpr int power_group = 8;

// A block per (8 images, 128 transforms, part of the samples), a thread per
// transform: the sum over its samples of (m r c^2) |S|^2 for each image, in
// the type of the case per 256 samples and then in double.
template <typename T>
__global__ void power_kernel(
	match_case<T> c,
	double *parts,
	std::int32_t segments
)
{
	// Per sample of a stride, the weights of the 8 images.
	__shared__ vector4<T> weights[stride_samples * 2];

	const auto first_image =
		static_cast<std::int32_t>(blockIdx.y) * power_group;
	const auto r =
		static_cast<std::int32_t>(blockIdx.x * blockDim.x + threadIdx.x);
	bool live = false;
	if (r < c.transforms)
	{
#pragma unroll
		for (int g = 0; g < power_group; ++g)
		{
			const auto image = first_image + g;
			live = live
				|| (image < c.images && c.flags[image * c.transforms + r] != 0);
		}
	}

	const auto samples = static_cast<std::size_t>(c.padded_samples);
	const auto slice = reinterpret_cast<const vector4<T> *>(
		c.slice_values + (live ? r : 0) * samples * 2
	);
	// The thread tid stores the weight of the image tid / 16 for the
	// sample tid % 16.
	const auto weight_image =
		first_image + static_cast<std::int32_t>(threadIdx.x) / stride_samples;
	const auto weight_sample =
		static_cast<std::int32_t>(threadIdx.x) % stride_samples;
	const auto weight_row = weight_image < c.images
		? c.q_power + weight_image * samples + weight_sample : nullptr;
	const auto weight_slot = reinterpret_cast<T *>(weights)
		+ weight_sample * power_group
		+ static_cast<std::int32_t>(threadIdx.x) / stride_samples;

	T sums[power_group];
	double totals[power_group];
#pragma unroll
	for (int g = 0; g < power_group; ++g)
	{
		sums[g] = T(0);
		totals[g] = 0.0;
	}

	const auto strides = c.padded_samples / stride_samples;
	const auto segment = static_cast<std::int32_t>(blockIdx.z);
	const auto first = static_cast<std::int32_t>(
		static_cast<std::int64_t>(strides) * segment / segments
	);
	const auto last = static_cast<std::int32_t>(
		static_cast<std::int64_t>(strides) * (segment + 1) / segments
	);
	T next_weight = weight_row != nullptr && first < last
		? weight_row[first * stride_samples] : T(0);
	for (std::int32_t stride = first; stride < last; ++stride)
	{
		*weight_slot = next_weight;
		__syncthreads();
		if (weight_row != nullptr && stride + 1 < last)
		{
			next_weight = weight_row[(stride + 1) * stride_samples];
		}
		if (live)
		{
#pragma unroll
			for (int pair = 0; pair < stride_samples / 2; ++pair)
			{
				const auto value = slice[stride * (stride_samples / 2) + pair];
				const T squares[2] = {
					value.x * value.x + value.y * value.y,
					value.z * value.z + value.w * value.w
				};
#pragma unroll
				for (int k = 0; k < 2; ++k)
				{
					const auto low = weights[(pair * 2 + k) * 2];
					const auto high = weights[(pair * 2 + k) * 2 + 1];
					sums[0] += low.x * squares[k];
					sums[1] += low.y * squares[k];
					sums[2] += low.z * squares[k];
					sums[3] += low.w * squares[k];
					sums[4] += high.x * squares[k];
					sums[5] += high.y * squares[k];
					sums[6] += high.z * squares[k];
					sums[7] += high.w * squares[k];
				}
			}
			if (((stride - first) & 15) == 15)
			{
#pragma unroll
				for (int g = 0; g < power_group; ++g)
				{
					totals[g] += static_cast<double>(sums[g]);
					sums[g] = T(0);
				}
			}
		}
		__syncthreads();
	}

	if (live)
	{
#pragma unroll
		for (int g = 0; g < power_group; ++g)
		{
			const auto image = first_image + g;
			if (image < c.images)
			{
				const auto pairs =
					static_cast<std::size_t>(c.images) * c.transforms;
				parts[segment * pairs + image * c.transforms + r] =
					totals[g] + static_cast<double>(sums[g]);
			}
		}
	}
}

// A thread per (image, transform): its parts, in order.
template <typename T>
__global__ void power_fold_kernel(
	match_case<T> c,
	const double *parts,
	std::int32_t segments,
	double *power
)
{
	const auto pairs = static_cast<std::size_t>(c.images) * c.transforms;
	const auto pair =
		static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
	if (pair < pairs && c.flags[pair] != 0)
	{
		double sum = 0.0;
		for (std::int32_t segment = 0; segment < segments; ++segment)
		{
			sum += parts[segment * pairs + pair];
		}
		power[pair] = sum;
	}
}

// A thread per hypothesis: the parts in order, then the posterior.
template <typename T, typename Part>
__global__ void fold_kernel(
	match_case<T> c,
	const Part *parts,
	std::int32_t segments,
	const double *power,
	T *posterior
)
{
	const auto count =
		static_cast<std::size_t>(c.images) * c.transforms * c.shifts;
	const auto index =
		static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
	if (index < count)
	{
		const auto prior = c.marks[index];
		auto out = prior;
		if (prior != c.skip)
		{
			double sum = 0.0;
			for (std::int32_t segment = 0; segment < segments; ++segment)
			{
				sum += static_cast<double>(parts[segment * count + index]);
			}
			const auto score = power != nullptr
				? 2.0 * sum - power[index / c.shifts] : sum;
			out = static_cast<T>(static_cast<double>(prior) + score);
		}
		posterior[index] = out;
	}
}

// A thread per stride of a slice or of an image side: its sum, loaded as
// the products load it.
template <typename T>
__global__ void floor_kernel(match_case<T> c, double *sink)
{
	const auto strides =
		static_cast<unsigned>(c.padded_samples / stride_samples);
	const auto stride = blockIdx.x * blockDim.x + threadIdx.x;
	const auto row = blockIdx.y;
	if (stride < strides)
	{
		const auto samples = static_cast<std::size_t>(c.padded_samples);
		const auto values = reinterpret_cast<const vector4<T> *>(
			row < static_cast<unsigned>(c.transforms)
				? c.slice_values + row * samples * 2
				: c.q + (row - c.transforms) * samples * 2
		) + static_cast<std::size_t>(stride)
			* (stride_samples / chunk_samples);
		T sum(0);
#pragma unroll
		for (int chunk = 0; chunk < stride_samples / chunk_samples; ++chunk)
		{
			const auto value = values[chunk];
			sum += (value.x + value.y) + (value.z + value.w);
		}
		sink[static_cast<std::size_t>(row) * strides + stride] =
			static_cast<double>(sum);
	}
}

} // namespace

template <typename T>
void launch_power(
	const match_case<T> &c,
	double *power,
	double *parts,
	int segments,
	cudaStream_t stream
)
{
	const dim3 grid(
		static_cast<unsigned>((c.transforms + 127) / 128),
		static_cast<unsigned>((c.images + power_group - 1) / power_group),
		static_cast<unsigned>(segments)
	);
	if (segments == 1)
	{
		power_kernel<T><<<grid, 128, 0, stream>>>(c, power, 1);
	}
	else
	{
		const auto pairs = static_cast<std::size_t>(c.images) * c.transforms;
		power_kernel<T><<<grid, 128, 0, stream>>>(c, parts, segments);
		power_fold_kernel<T><<<
			static_cast<unsigned>((pairs + 255) / 256), 256, 0, stream
		>>>(c, parts, segments, power);
	}
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_fold(
	const match_case<T> &c,
	const void *parts,
	bool double_parts,
	int segments,
	const double *power,
	T *posterior,
	cudaStream_t stream
)
{
	const auto count =
		static_cast<std::size_t>(c.images) * c.transforms * c.shifts;
	const auto blocks = static_cast<unsigned>((count + 255) / 256);
	if (double_parts)
	{
		fold_kernel<T, double><<<blocks, 256, 0, stream>>>(
			c, static_cast<const double *>(parts), segments, power, posterior
		);
	}
	else
	{
		fold_kernel<T, T><<<blocks, 256, 0, stream>>>(
			c, static_cast<const T *>(parts), segments, power, posterior
		);
	}
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_floor(const match_case<T> &c, double *sink, cudaStream_t stream)
{
	const dim3 grid(
		static_cast<unsigned>((c.padded_samples / stride_samples + 255) / 256),
		static_cast<unsigned>(c.transforms + c.images)
	);
	floor_kernel<T><<<grid, 256, 0, stream>>>(c, sink);
	SPIKE_CHECK(cudaGetLastError());
}

#define SPIKE_INSTANTIATE(T)                                               \
	template void launch_power<T>(                                          \
		const match_case<T> &, double *, double *, int, cudaStream_t);      \
	template void launch_fold<T>(                                           \
		const match_case<T> &, const void *, bool, int, const double *,     \
		T *, cudaStream_t);                                                 \
	template void launch_floor<T>(                                          \
		const match_case<T> &, double *, cudaStream_t);

SPIKE_INSTANTIATE(float)
SPIKE_INSTANTIATE(double)

} // namespace spike
