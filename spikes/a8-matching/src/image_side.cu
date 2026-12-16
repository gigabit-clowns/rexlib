// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike, stage Q: the image side of the products, the phases of the
// shifts, the lists of live transforms, and the probe of the error.

#include "spike.hpp"

namespace spike
{

namespace
{

template <typename T>
__device__ inline const T *get_image_element(
	const match_case<T> &c,
	unsigned image,
	const sample_point &point
) noexcept
{
	const auto row = point.ky < 0 ? point.ky + c.n : point.ky;
	const auto columns = c.n / 2 + 1;
	return c.image_data
		+ ((static_cast<std::size_t>(image) * c.n + row) * columns + point.kx)
		* 2;
}

// m r of a sample.
template <typename T>
__device__ inline T get_sample_weight(
	const match_case<T> &c,
	const sample_point &point
) noexcept
{
	return static_cast<T>(point.kx == 0 ? 1 : 2) * c.radial[point.shell];
}

// A thread per (image, sample): m r c X and m r c^2.
template <typename T>
__global__ void image_side_kernel(match_case<T> c)
{
	const auto image = blockIdx.y;
	const auto k = blockIdx.x * blockDim.x + threadIdx.x;
	if (k < static_cast<unsigned>(c.padded_samples))
	{
		const auto point = c.table[k];
		T real(0);
		T imaginary(0);
		T power(0);
		if (point.shell >= 0)
		{
			const auto x = get_image_element(c, image, point);
			const auto transfer = c.transfer[image](
				static_cast<T>(point.kx), static_cast<T>(point.ky)
			);
			const auto scaled = get_sample_weight(c, point) * transfer;
			real = scaled * x[0];
			imaginary = scaled * x[1];
			power = scaled * transfer;
		}
		const auto at =
			static_cast<std::size_t>(image) * c.padded_samples + k;
		c.q[at * 2] = real;
		c.q[at * 2 + 1] = imaginary;
		c.q_power[at] = power;
	}
}

// A thread per (shift, sample): the product of the factors of the two axes.
template <typename T>
__global__ void phases_kernel(match_case<T> c)
{
	const auto shift = blockIdx.y;
	const auto k = blockIdx.x * blockDim.x + threadIdx.x;
	if (k < static_cast<unsigned>(c.padded_samples))
	{
		const auto point = c.table[k];
		T real(0);
		T imaginary(0);
		if (point.shell >= 0)
		{
			const auto row = point.ky < 0 ? point.ky + c.n : point.ky;
			const auto columns = c.n / 2 + 1;
			const auto a = c.shift_x
				+ (static_cast<std::size_t>(shift) * columns + point.kx) * 2;
			const auto b = c.shift_y
				+ (static_cast<std::size_t>(shift) * c.n + row) * 2;
			real = a[0] * b[0] - a[1] * b[1];
			imaginary = a[0] * b[1] + a[1] * b[0];
		}
		const auto at =
			static_cast<std::size_t>(shift) * c.padded_samples + k;
		c.phases[at * 2] = real;
		c.phases[at * 2 + 1] = imaginary;
	}
}

// A thread per (image, sample): X, c and m r, apart.
template <typename T>
__global__ void packed_images_kernel(match_case<T> c)
{
	const auto image = blockIdx.y;
	const auto k = blockIdx.x * blockDim.x + threadIdx.x;
	if (k < static_cast<unsigned>(c.padded_samples))
	{
		const auto point = c.table[k];
		T real(0);
		T imaginary(0);
		T transfer(0);
		T weight(0);
		if (point.shell >= 0)
		{
			const auto x = get_image_element(c, image, point);
			real = x[0];
			imaginary = x[1];
			transfer = c.transfer[image](
				static_cast<T>(point.kx), static_cast<T>(point.ky)
			);
			weight = get_sample_weight(c, point);
		}
		const auto at =
			static_cast<std::size_t>(image) * c.padded_samples + k;
		c.packed_image[at * 2] = real;
		c.packed_image[at * 2 + 1] = imaginary;
		c.packed_transfer[at] = transfer;
		if (image == 0)
		{
			c.packed_weight[k] = weight;
		}
	}
}

// A block per image: the sum of m r |X|^2, in double, in a fixed order.
template <typename T>
__global__ void image_power_kernel(match_case<T> c)
{
	__shared__ double partial[256];
	const auto image = blockIdx.x;
	double sum = 0.0;
	for (auto k = threadIdx.x; k < static_cast<unsigned>(c.sample_count);
		k += blockDim.x)
	{
		const auto point = c.table[k];
		if (point.shell >= 0)
		{
			const auto x = get_image_element(c, image, point);
			const auto weight =
				static_cast<double>(get_sample_weight(c, point));
			const auto real = static_cast<double>(x[0]);
			const auto imaginary = static_cast<double>(x[1]);
			sum += weight * (real * real + imaginary * imaginary);
		}
	}
	partial[threadIdx.x] = sum;
	__syncthreads();
	for (unsigned width = blockDim.x / 2; width != 0; width /= 2)
	{
		if (threadIdx.x < width)
		{
			partial[threadIdx.x] += partial[threadIdx.x + width];
		}
		__syncthreads();
	}
	if (threadIdx.x == 0)
	{
		c.image_power[image] = partial[0];
	}
}

// A thread per (image, transform): whether a shift of it is live.
template <typename T>
__global__ void flags_kernel(match_case<T> c)
{
	const auto pair = blockIdx.x * blockDim.x + threadIdx.x;
	if (pair < static_cast<unsigned>(c.images * c.transforms))
	{
		const auto marks =
			c.marks + static_cast<std::size_t>(pair) * c.shifts;
		std::int32_t live = 0;
		for (std::int32_t t = 0; t < c.shifts; ++t)
		{
			live |= marks[t] != c.skip ? 1 : 0;
		}
		c.flags[pair] = live;
	}
}

// A thread per transform: whether an image keeps it.
template <typename T>
__global__ void used_kernel(match_case<T> c)
{
	const auto r = blockIdx.x * blockDim.x + threadIdx.x;
	if (r < static_cast<unsigned>(c.transforms))
	{
		std::int32_t used = 0;
		for (std::int32_t image = 0; image < c.images; ++image)
		{
			used |= c.flags[image * c.transforms + r];
		}
		c.used[r] = used;
	}
}

constexpr std::int32_t list_chunk = 64;

// A thread per (image, chunk of transforms): its count of live ones.
template <typename T>
__global__ void chunk_counts_kernel(match_case<T> c)
{
	const auto chunks = (c.transforms + list_chunk - 1) / list_chunk;
	const auto index = blockIdx.x * blockDim.x + threadIdx.x;
	if (index < static_cast<unsigned>(c.images * chunks))
	{
		const auto image = static_cast<std::int32_t>(index) / chunks;
		const auto chunk = static_cast<std::int32_t>(index) % chunks;
		const auto flags = c.flags + image * c.transforms;
		std::int32_t count = 0;
		for (auto r = chunk * list_chunk;
			r < c.transforms && r < (chunk + 1) * list_chunk; ++r)
		{
			count += flags[r];
		}
		c.chunk_counts[index] = count;
	}
}

// A thread per (image, transform): a live one writes itself at its rank.
template <typename T>
__global__ void lists_kernel(match_case<T> c)
{
	const auto chunks = (c.transforms + list_chunk - 1) / list_chunk;
	const auto pair = blockIdx.x * blockDim.x + threadIdx.x;
	if (pair < static_cast<unsigned>(c.images * c.transforms))
	{
		const auto image = static_cast<std::int32_t>(pair) / c.transforms;
		const auto r = static_cast<std::int32_t>(pair) % c.transforms;
		const auto counts = c.chunk_counts + image * chunks;
		const auto flags = c.flags + image * c.transforms;
		if (r == 0)
		{
			std::int32_t total = 0;
			for (std::int32_t chunk = 0; chunk < chunks; ++chunk)
			{
				total += counts[chunk];
			}
			c.counts[image] = total;
		}
		if (flags[r] != 0)
		{
			std::int32_t rank = 0;
			const auto chunk = r / list_chunk;
			for (std::int32_t before = 0; before < chunk; ++before)
			{
				rank += counts[before];
			}
			for (auto before = chunk * list_chunk; before < r; ++before)
			{
				rank += flags[before];
			}
			c.lists[image * c.transforms + rank] = r;
		}
	}
}

// A thread per probe (image, transform, shift): the score and the sum of
// the moduli of its terms, in double, from the slices and the image side
// the device holds.
template <typename T>
__global__ void probe_kernel(
	match_case<T> c,
	const std::int32_t *probes,
	std::int32_t count,
	double *score,
	double *scale
)
{
	const auto index = blockIdx.x * blockDim.x + threadIdx.x;
	if (index < static_cast<unsigned>(count))
	{
		const auto image = probes[index * 3];
		const auto r = probes[index * 3 + 1];
		const auto shift = probes[index * 3 + 2];
		const auto samples = static_cast<std::size_t>(c.padded_samples);
		const auto s = c.slice_values + r * samples * 2;
		const auto q = c.q + image * samples * 2;
		const auto power = c.q_power + image * samples;
		const auto p = c.phases + shift * samples * 2;
		double cross = 0.0;
		double square = 0.0;
		double moduli = 0.0;
		for (std::int32_t k = 0; k < c.sample_count; ++k)
		{
			const auto s_re = static_cast<double>(s[k * 2]);
			const auto s_im = static_cast<double>(s[k * 2 + 1]);
			const auto q_re = static_cast<double>(q[k * 2]);
			const auto q_im = static_cast<double>(q[k * 2 + 1]);
			const auto p_re = static_cast<double>(p[k * 2]);
			const auto p_im = static_cast<double>(p[k * 2 + 1]);
			const auto t_re = q_re * p_re - q_im * p_im;
			const auto t_im = q_re * p_im + q_im * p_re;
			const auto s_square = s_re * s_re + s_im * s_im;
			const auto weight = static_cast<double>(power[k]);
			cross += s_re * t_re + s_im * t_im;
			square += weight * s_square;
			moduli += 2.0 * sqrt(s_square * (t_re * t_re + t_im * t_im))
				+ fabs(weight) * s_square;
		}
		score[index] = 2.0 * cross - square;
		scale[index] = moduli;
	}
}

// A thread per (image, shift, sample): Q p.
template <typename T>
__global__ void shifted_images_kernel(match_case<T> c, T *values)
{
	const auto row = blockIdx.y;
	const auto k = blockIdx.x * blockDim.x + threadIdx.x;
	if (k < static_cast<unsigned>(c.padded_samples))
	{
		const auto image = row / c.shifts;
		const auto shift = row % c.shifts;
		const auto samples = static_cast<std::size_t>(c.padded_samples);
		const auto q = c.q + (image * samples + k) * 2;
		const auto p = c.phases + (shift * samples + k) * 2;
		const auto out = values + (row * samples + k) * 2;
		out[0] = q[0] * p[0] - q[1] * p[1];
		out[1] = q[0] * p[1] + q[1] * p[0];
	}
}

unsigned get_block_count(std::int64_t count, int width)
{
	return static_cast<unsigned>((count + width - 1) / width);
}

} // namespace

template <typename T>
void launch_image_side(const match_case<T> &c, cudaStream_t stream)
{
	const auto columns = get_block_count(c.padded_samples, 256);
	image_side_kernel<T><<<
		dim3(columns, static_cast<unsigned>(c.images)), 256, 0, stream
	>>>(c);
	phases_kernel<T><<<
		dim3(columns, static_cast<unsigned>(c.shifts)), 256, 0, stream
	>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_packed_images(const match_case<T> &c, cudaStream_t stream)
{
	const auto columns = get_block_count(c.padded_samples, 256);
	packed_images_kernel<T><<<
		dim3(columns, static_cast<unsigned>(c.images)), 256, 0, stream
	>>>(c);
	image_power_kernel<T><<<
		static_cast<unsigned>(c.images), 256, 0, stream
	>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_lists(const match_case<T> &c, cudaStream_t stream)
{
	const auto pairs = static_cast<std::int64_t>(c.images) * c.transforms;
	const auto chunks = (c.transforms + list_chunk - 1) / list_chunk;
	flags_kernel<T><<<get_block_count(pairs, 256), 256, 0, stream>>>(c);
	if (c.used != nullptr)
	{
		used_kernel<T><<<
			get_block_count(c.transforms, 256), 256, 0, stream
		>>>(c);
	}
	chunk_counts_kernel<T><<<
		get_block_count(static_cast<std::int64_t>(c.images) * chunks, 256),
		256, 0, stream
	>>>(c);
	lists_kernel<T><<<get_block_count(pairs, 256), 256, 0, stream>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_probe(
	const match_case<T> &c,
	const std::int32_t *probes,
	int count,
	double *score,
	double *scale,
	cudaStream_t stream
)
{
	probe_kernel<T><<<get_block_count(count, 64), 64, 0, stream>>>(
		c, probes, count, score, scale
	);
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_shifted_images(
	const match_case<T> &c,
	T *values,
	cudaStream_t stream
)
{
	shifted_images_kernel<T><<<
		dim3(
			get_block_count(c.padded_samples, 256),
			static_cast<unsigned>(c.images * c.shifts)
		),
		256, 0, stream
	>>>(c, values);
	SPIKE_CHECK(cudaGetLastError());
}

#define SPIKE_INSTANTIATE(T)                                               \
	template void launch_image_side<T>(const match_case<T> &, cudaStream_t); \
	template void launch_packed_images<T>(                                  \
		const match_case<T> &, cudaStream_t);                               \
	template void launch_lists<T>(const match_case<T> &, cudaStream_t);     \
	template void launch_probe<T>(                                          \
		const match_case<T> &, const std::int32_t *, int, double *,         \
		double *, cudaStream_t);                                            \
	template void launch_shifted_images<T>(                                 \
		const match_case<T> &, T *, cudaStream_t);

SPIKE_INSTANTIATE(float)
SPIKE_INSTANTIATE(double)

} // namespace spike
