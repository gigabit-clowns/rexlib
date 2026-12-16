// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike, M3d: the complex128 product on FP64 tensor cores, as
// mma.sync m8n8k4. Written from the PTX ISA.
//
// The lane (g, t) = (lane / 4, lane % 4) holds (g, t) of the left operand
// (8 x 4), (k, n) = (t, g) of the right one (4 x 8), and (g, 2 t) and
// (g, 2 t + 1) of the sums (8 x 8).

#include "product.cuh"

namespace spike
{

namespace
{

__device__ inline void multiply_add(
	double (&sums)[2],
	double a,
	double b
) noexcept
{
	double d0;
	double d1;
	asm volatile(
		"mma.sync.aligned.m8n8k4.row.col.f64.f64.f64.f64 "
		"{%0, %1}, {%2}, {%3}, {%4, %5};\n"
		: "=d"(d0), "=d"(d1)
		: "d"(a), "d"(b), "d"(sums[0]), "d"(sums[1])
	);
	sums[0] = d0;
	sums[1] = d1;
}

__device__ inline double get_term(const vector4<double> &value, int t) noexcept
{
	return (&value.x)[t];
}

// A block of 2 x 2 warps, each owning 16 shifts x 32 transforms: 32 x 64.
// A stride is 8 samples, four chunks, each a step of the product.
__global__ void double_tensor_product_kernel(
	match_case<double> c,
	product_arguments arguments
)
{
	constexpr int Rows = 32;
	constexpr int Columns = 64;
	constexpr int Chunks = 4;
	constexpr int left_fragments = 2;
	constexpr int right_fragments = 4;

	__shared__ vector4<double> left[Chunks * Rows];
	__shared__ vector4<double> right[Chunks * Columns];

	const auto row_tile = static_cast<std::int32_t>(blockIdx.y);
	const auto column_tile = static_cast<std::int32_t>(blockIdx.x);
	const auto segment = static_cast<std::int32_t>(blockIdx.z);
	const auto list = get_tile_list(c, row_tile, Rows);
	if (column_tile * Columns >= c.counts[list])
	{
		return;
	}

	constexpr int Threads = 128;
	const row_filler<double, Rows, Chunks, Threads> rows(c, row_tile);
	const column_filler<double, Columns, Chunks, Threads> columns(
		c, list, column_tile
	);
	const auto warp = static_cast<int>(threadIdx.x) >> 5;
	const auto lane = static_cast<int>(threadIdx.x) & 31;
	const auto g = lane >> 2;
	const auto t = lane & 3;
	const auto left0 = (warp >> 1) * 16;
	const auto right0 = (warp & 1) * 32;

	double sums[left_fragments][right_fragments][2];
#pragma unroll
	for (int i = 0; i < left_fragments; ++i)
	{
#pragma unroll
		for (int j = 0; j < right_fragments; ++j)
		{
			sums[i][j][0] = 0.0;
			sums[i][j][1] = 0.0;
		}
	}

	const auto strides = c.padded_samples / (Chunks * chunk_samples);
	const auto first = static_cast<std::int32_t>(
		static_cast<std::int64_t>(strides) * segment / arguments.segments
	);
	const auto last = static_cast<std::int32_t>(
		static_cast<std::int64_t>(strides) * (segment + 1)
		/ arguments.segments
	);
	vector4<double> next_rows[
		row_filler<double, Rows, Chunks, Threads>::count
	];
	vector4<double> next_columns[
		column_filler<double, Columns, Chunks, Threads>::count
	];
	if (first < last)
	{
		rows.fetch(next_rows, first * Chunks);
		columns.fetch(next_columns, first * Chunks);
	}
	for (auto stride = first; stride < last; ++stride)
	{
		rows.store(left, next_rows);
		columns.store(right, next_columns);
		__syncthreads();
		if (stride + 1 < last)
		{
			rows.fetch(next_rows, (stride + 1) * Chunks);
			columns.fetch(next_columns, (stride + 1) * Chunks);
		}
#pragma unroll
		for (int chunk = 0; chunk < Chunks; ++chunk)
		{
			double a[left_fragments];
			double b[right_fragments];
#pragma unroll
			for (int i = 0; i < left_fragments; ++i)
			{
				a[i] = get_term(left[chunk * Rows + left0 + i * 8 + g], t);
			}
#pragma unroll
			for (int j = 0; j < right_fragments; ++j)
			{
				b[j] =
					get_term(right[chunk * Columns + right0 + j * 8 + g], t);
			}
#pragma unroll
			for (int i = 0; i < left_fragments; ++i)
			{
#pragma unroll
				for (int j = 0; j < right_fragments; ++j)
				{
					multiply_add(sums[i][j], a[i], b[j]);
				}
			}
		}
		__syncthreads();
	}

#pragma unroll
	for (int i = 0; i < left_fragments; ++i)
	{
		const auto row = get_tile_row(c, row_tile, Rows, left0 + i * 8 + g);
#pragma unroll
		for (int j = 0; j < right_fragments; ++j)
		{
#pragma unroll
			for (int e = 0; e < 2; ++e)
			{
				const auto r = get_tile_column(
					c, list, column_tile, Columns, right0 + j * 8 + 2 * t + e
				);
				write_part(c, arguments, segment, row, r, sums[i][j][e]);
			}
		}
	}
}

// One warp: an 8 x 4 by 4 x 8 product of small integers.
__global__ void double_unit_test_kernel(double *out)
{
	const auto lane = static_cast<int>(threadIdx.x);
	const auto g = lane >> 2;
	const auto t = lane & 3;
	double sums[2] = { 0.0, 0.0 };
	multiply_add(
		sums,
		static_cast<double>(g * 4 + t - 13),
		static_cast<double>((t * 3 + g * 5) % 7 - 3)
	);
	out[g * 8 + 2 * t] = sums[0];
	out[g * 8 + 2 * t + 1] = sums[1];
}

} // namespace

bool launch_double_tensor_product(
	const match_case<double> &c,
	const product_options &,
	const product_arguments &arguments,
	cudaStream_t stream
)
{
	const dim3 grid(
		static_cast<unsigned>((c.transforms + 63) / 64),
		static_cast<unsigned>(
			c.shared_lists != 0
				? (c.images * c.shifts + 31) / 32
				: c.images * ((c.shifts + 31) / 32)
		),
		static_cast<unsigned>(arguments.segments)
	);
	double_tensor_product_kernel<<<grid, 128, 0, stream>>>(c, arguments);
	return true;
}

bool test_f64_unit(cudaStream_t stream)
{
	double *device = nullptr;
	SPIKE_CHECK(cudaMalloc(&device, 64 * sizeof(double)));
	double_unit_test_kernel<<<1, 32, 0, stream>>>(device);
	double got[64];
	const auto status = cudaMemcpyAsync(
		got, device, sizeof(got), cudaMemcpyDeviceToHost, stream
	);
	const auto synced = cudaStreamSynchronize(stream);
	cudaFree(device);
	if (status != cudaSuccess || synced != cudaSuccess)
	{
		cudaGetLastError();
		return false;
	}
	for (int row = 0; row < 8; ++row)
	{
		for (int n = 0; n < 8; ++n)
		{
			double expected = 0.0;
			for (int k = 0; k < 4; ++k)
			{
				expected += static_cast<double>(row * 4 + k - 13)
					* static_cast<double>((k * 3 + n * 5) % 7 - 3);
			}
			if (got[row * 8 + n] != expected)
			{
				return false;
			}
		}
	}
	return true;
}

} // namespace spike
