// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: the per-shell sums of correlate_ctf_slices, on the slices
// of stage E and the image side of stage Q.
//
// For an image i and a sample k, over its transforms r and shifts t of
// weight w: cross(k) = Re(Q(k) sum_r conj(S_r(k)) F_r(k)), with
// F_r(k) = sum_t w p_t(k), and power(k) = q_power(k) sum_r |S_r(k)|^2
// sum_t w.

#include "spike.hpp"

namespace spike
{

namespace
{

struct sample_terms
{
	double cross;
	double power;
};

// The terms of a sample for a transform: the shifts in order, in the type
// of the case.
template <typename T>
__device__ inline sample_terms get_terms(
	const match_case<T> &c,
	std::int32_t image,
	std::int32_t r,
	std::int32_t k
) noexcept
{
	const auto samples = static_cast<std::size_t>(c.padded_samples);
	const auto weights =
		c.marks + (static_cast<std::size_t>(image) * c.transforms + r)
		* c.shifts;
	T f_real(0);
	T f_imaginary(0);
	T total(0);
	for (std::int32_t t = 0; t < c.shifts; ++t)
	{
		const auto weight = weights[t];
		if (weight != c.skip)
		{
			const auto p = c.phases + (t * samples + k) * 2;
			f_real += weight * p[0];
			f_imaginary += weight * p[1];
			total += weight;
		}
	}
	const auto s = c.slice_values + (r * samples + k) * 2;
	const auto q = c.q + (image * samples + k) * 2;
	// conj(S) F
	const auto z_real = s[0] * f_real + s[1] * f_imaginary;
	const auto z_imaginary = s[0] * f_imaginary - s[1] * f_real;
	sample_terms terms;
	terms.cross = static_cast<double>(q[0] * z_real - q[1] * z_imaginary);
	terms.power = static_cast<double>(
		c.q_power[image * samples + k] * (s[0] * s[0] + s[1] * s[1]) * total
	);
	return terms;
}

// K1. A block per (image, live transform), its threads over the samples:
// atomicAdd into the sums of the samples of the image.
template <typename T>
__global__ void atomic_kernel(correlate_case<T> c)
{
	const auto image = static_cast<std::int32_t>(blockIdx.y);
	const auto position = static_cast<std::int32_t>(blockIdx.x);
	if (position >= c.m.counts[image])
	{
		return;
	}
	const auto r = c.m.lists[image * c.m.transforms + position];
	const auto samples = static_cast<std::size_t>(c.m.padded_samples);
	for (auto k = static_cast<std::int32_t>(threadIdx.x);
		k < c.m.sample_count; k += blockDim.x)
	{
		const auto terms = get_terms(c.m, image, r, k);
		atomicAdd(
			c.atomic_cross + image * samples + k,
			static_cast<T>(terms.cross)
		);
		atomicAdd(
			c.atomic_power + image * samples + k,
			static_cast<T>(terms.power)
		);
	}
}

// K2. A thread per (image, sample): its live transforms in order, in
// double.
template <typename T>
__global__ void samples_kernel(correlate_case<T> c)
{
	const auto image = static_cast<std::int32_t>(blockIdx.y);
	const auto k =
		static_cast<std::int32_t>(blockIdx.x * blockDim.x + threadIdx.x);
	if (k < c.m.padded_samples)
	{
		double cross = 0.0;
		double power = 0.0;
		if (k < c.m.sample_count)
		{
			const auto list = c.m.lists + image * c.m.transforms;
			const auto count = c.m.counts[image];
			for (std::int32_t position = 0; position < count; ++position)
			{
				const auto terms = get_terms(c.m, image, list[position], k);
				cross += terms.cross;
				power += terms.power;
			}
		}
		const auto at =
			static_cast<std::size_t>(image) * c.m.padded_samples + k;
		c.sample_cross[at] = cross;
		c.sample_power[at] = power;
	}
}

template <typename T>
__device__ inline sample_terms read_sample(
	const correlate_case<T> &c,
	bool from_atomic,
	std::int32_t image,
	std::int32_t k
) noexcept
{
	const auto at = static_cast<std::size_t>(image) * c.m.padded_samples + k;
	sample_terms terms;
	if (from_atomic)
	{
		terms.cross = static_cast<double>(c.atomic_cross[at]);
		terms.power = static_cast<double>(c.atomic_power[at]);
	}
	else
	{
		terms.cross = c.sample_cross[at];
		terms.power = c.sample_power[at];
	}
	return terms;
}

template <typename T>
__device__ inline void add_to_accumulators(
	const correlate_case<T> &c,
	std::int32_t row,
	std::int32_t shell,
	double cross,
	double power
) noexcept
{
	const auto at = row * (c.m.n / 2 + 1) + shell;
	c.cross[at] = static_cast<T>(static_cast<double>(c.cross[at]) + cross);
	c.power[at] = static_cast<T>(static_cast<double>(c.power[at]) + power);
}

// The shells of a shell-sorted table. A thread per (accumulator row,
// shell): the samples of its segment in order, image after image when
// there is one pair.
template <typename T>
__global__ void segment_sums_kernel(correlate_case<T> c, bool from_atomic)
{
	const auto shells = c.m.last_shell + 1;
	const auto rows = c.pair_per_image != 0 ? c.m.images : 1;
	const auto index =
		static_cast<std::int32_t>(blockIdx.x * blockDim.x + threadIdx.x);
	if (index < rows * shells)
	{
		const auto row = index / shells;
		const auto shell = index % shells;
		double cross = 0.0;
		double power = 0.0;
		const auto first_image = c.pair_per_image != 0 ? row : 0;
		const auto last_image = c.pair_per_image != 0 ? row + 1 : c.m.images;
		for (auto image = first_image; image < last_image; ++image)
		{
			for (auto k = c.m.segments[shell]; k < c.m.segments[shell + 1];
				++k)
			{
				const auto terms = read_sample(c, from_atomic, image, k);
				cross += terms.cross;
				power += terms.power;
			}
		}
		add_to_accumulators(c, row, shell, cross, power);
	}
}

// The shells of a row-major table. A thread per (image, slab of rows,
// shell): the rows of its slab in order, and in each the samples of its
// shell, which are a run of columns.
template <typename T>
__global__ void slab_sums_kernel(correlate_case<T> c, bool from_atomic)
{
	const auto shells = c.m.last_shell + 1;
	const auto slabs = (c.m.n + c.slab_rows - 1) / c.slab_rows;
	const auto image = static_cast<std::int32_t>(blockIdx.y);
	const auto index =
		static_cast<std::int32_t>(blockIdx.x * blockDim.x + threadIdx.x);
	if (index < slabs * shells)
	{
		const auto slab = index / shells;
		const auto shell = index % shells;
		double cross = 0.0;
		double power = 0.0;
		for (auto row = slab * c.slab_rows;
			row < c.m.n && row < (slab + 1) * c.slab_rows; ++row)
		{
			const auto k_y = rexlib::portable::signed_frequency(row, c.m.n);
			const auto count = c.m.row_offsets[row + 1] - c.m.row_offsets[row];
			const auto inner = static_cast<double>(shell) - 0.5;
			const auto square = inner * inner
				- static_cast<double>(k_y) * static_cast<double>(k_y);
			auto k_x = square > 0.0 ? static_cast<std::int32_t>(sqrt(square)) : 0;
			while (k_x > 0
				&& rexlib::portable::get_slice_shell(c.m.n, k_x - 1, k_y)
					>= shell)
			{
				--k_x;
			}
			while (k_x < count
				&& rexlib::portable::get_slice_shell(c.m.n, k_x, k_y) < shell)
			{
				++k_x;
			}
			for (; k_x < count
				&& rexlib::portable::get_slice_shell(c.m.n, k_x, k_y) == shell;
				++k_x)
			{
				const auto terms = read_sample(
					c, from_atomic, image, c.m.row_offsets[row] + k_x
				);
				cross += terms.cross;
				power += terms.power;
			}
		}
		const auto at =
			(static_cast<std::size_t>(image) * slabs + slab) * shells + shell;
		c.slab_cross[at] = cross;
		c.slab_power[at] = power;
	}
}

// A thread per (accumulator row, shell): the slabs in order.
template <typename T>
__global__ void slab_fold_kernel(correlate_case<T> c)
{
	const auto shells = c.m.last_shell + 1;
	const auto slabs = (c.m.n + c.slab_rows - 1) / c.slab_rows;
	const auto rows = c.pair_per_image != 0 ? c.m.images : 1;
	const auto index =
		static_cast<std::int32_t>(blockIdx.x * blockDim.x + threadIdx.x);
	if (index < rows * shells)
	{
		const auto row = index / shells;
		const auto shell = index % shells;
		double cross = 0.0;
		double power = 0.0;
		const auto first_image = c.pair_per_image != 0 ? row : 0;
		const auto last_image = c.pair_per_image != 0 ? row + 1 : c.m.images;
		for (auto image = first_image; image < last_image; ++image)
		{
			for (std::int32_t slab = 0; slab < slabs; ++slab)
			{
				const auto at =
					(static_cast<std::size_t>(image) * slabs + slab) * shells
					+ shell;
				cross += c.slab_cross[at];
				power += c.slab_power[at];
			}
		}
		add_to_accumulators(c, row, shell, cross, power);
	}
}

// K3. A thread per (image, live transform, shell): the samples of the
// segment in order.
template <typename T>
__global__ void pairs_kernel(correlate_case<T> c)
{
	const auto shells = c.m.last_shell + 1;
	const auto image = static_cast<std::int32_t>(blockIdx.z);
	const auto position = static_cast<std::int32_t>(blockIdx.y);
	const auto shell =
		static_cast<std::int32_t>(blockIdx.x * blockDim.x + threadIdx.x);
	if (shell < shells && position < c.m.counts[image])
	{
		const auto r = c.m.lists[image * c.m.transforms + position];
		double cross = 0.0;
		double power = 0.0;
		for (auto k = c.m.segments[shell]; k < c.m.segments[shell + 1]; ++k)
		{
			const auto terms = get_terms(c.m, image, r, k);
			cross += terms.cross;
			power += terms.power;
		}
		const auto at =
			(static_cast<std::size_t>(image) * c.m.transforms + position)
			* shells + shell;
		c.pair_cross[at] = cross;
		c.pair_power[at] = power;
	}
}

// A thread per (accumulator row, shell): the live transforms in order.
template <typename T>
__global__ void pairs_fold_kernel(correlate_case<T> c)
{
	const auto shells = c.m.last_shell + 1;
	const auto rows = c.pair_per_image != 0 ? c.m.images : 1;
	const auto index =
		static_cast<std::int32_t>(blockIdx.x * blockDim.x + threadIdx.x);
	if (index < rows * shells)
	{
		const auto row = index / shells;
		const auto shell = index % shells;
		double cross = 0.0;
		double power = 0.0;
		const auto first_image = c.pair_per_image != 0 ? row : 0;
		const auto last_image = c.pair_per_image != 0 ? row + 1 : c.m.images;
		for (auto image = first_image; image < last_image; ++image)
		{
			for (std::int32_t position = 0; position < c.m.counts[image];
				++position)
			{
				const auto at =
					(static_cast<std::size_t>(image) * c.m.transforms
						+ position) * shells + shell;
				cross += c.pair_cross[at];
				power += c.pair_power[at];
			}
		}
		add_to_accumulators(c, row, shell, cross, power);
	}
}

unsigned get_block_count(std::int64_t count, int width)
{
	return static_cast<unsigned>((count + width - 1) / width);
}

} // namespace

template <typename T>
void launch_correlate_atomic(const correlate_case<T> &c, cudaStream_t stream)
{
	const auto bytes = static_cast<std::size_t>(c.m.images)
		* c.m.padded_samples * sizeof(T);
	SPIKE_CHECK(cudaMemsetAsync(c.atomic_cross, 0, bytes, stream));
	SPIKE_CHECK(cudaMemsetAsync(c.atomic_power, 0, bytes, stream));
	atomic_kernel<T><<<
		dim3(
			static_cast<unsigned>(c.m.transforms),
			static_cast<unsigned>(c.m.images)
		),
		256, 0, stream
	>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_correlate_samples(const correlate_case<T> &c, cudaStream_t stream)
{
	samples_kernel<T><<<
		dim3(
			get_block_count(c.m.padded_samples, 128),
			static_cast<unsigned>(c.m.images)
		),
		128, 0, stream
	>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_shell_sums(
	const correlate_case<T> &c,
	bool from_atomic,
	cudaStream_t stream
)
{
	const auto shells = c.m.last_shell + 1;
	const auto rows = c.pair_per_image != 0 ? c.m.images : 1;
	if (c.m.segments != nullptr)
	{
		segment_sums_kernel<T><<<
			get_block_count(rows * shells, 64), 64, 0, stream
		>>>(c, from_atomic);
	}
	else
	{
		const auto slabs = (c.m.n + c.slab_rows - 1) / c.slab_rows;
		slab_sums_kernel<T><<<
			dim3(
				get_block_count(slabs * shells, 64),
				static_cast<unsigned>(c.m.images)
			),
			64, 0, stream
		>>>(c, from_atomic);
		slab_fold_kernel<T><<<
			get_block_count(rows * shells, 64), 64, 0, stream
		>>>(c);
	}
	SPIKE_CHECK(cudaGetLastError());
}

template <typename T>
void launch_correlate_pairs(const correlate_case<T> &c, cudaStream_t stream)
{
	const auto shells = c.m.last_shell + 1;
	const auto rows = c.pair_per_image != 0 ? c.m.images : 1;
	pairs_kernel<T><<<
		dim3(
			get_block_count(shells, 32),
			static_cast<unsigned>(c.m.transforms),
			static_cast<unsigned>(c.m.images)
		),
		32, 0, stream
	>>>(c);
	pairs_fold_kernel<T><<<
		get_block_count(rows * shells, 64), 64, 0, stream
	>>>(c);
	SPIKE_CHECK(cudaGetLastError());
}

#define SPIKE_INSTANTIATE(T)                                               \
	template void launch_correlate_atomic<T>(                               \
		const correlate_case<T> &, cudaStream_t);                           \
	template void launch_correlate_samples<T>(                              \
		const correlate_case<T> &, cudaStream_t);                           \
	template void launch_shell_sums<T>(                                     \
		const correlate_case<T> &, bool, cudaStream_t);                     \
	template void launch_correlate_pairs<T>(                                \
		const correlate_case<T> &, cudaStream_t);

SPIKE_INSTANTIATE(float)
SPIKE_INSTANTIATE(double)

} // namespace spike
