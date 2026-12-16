// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike, M3: M2's blocking with the products on tensor cores, as
// mma.sync m16n8k8 in TF32 fed by ldmatrix. Written from the PTX ISA and
// the description of T2-RELION (Fu et al., SC '25).
//
// A fragment of the left operand (16 x 8) holds, in the lane (g, t) =
// (lane / 4, lane % 4): (g, t), (g + 8, t), (g, t + 4), (g + 8, t + 4).
// One of the right operand (8 x 8, k x n): (k, n) = (t, g), (t + 4, g).
// One of the sums (16 x 8): (g, 2 t), (g, 2 t + 1), (g + 8, 2 t),
// (g + 8, 2 t + 1).

#include "product.cuh"

namespace spike
{

namespace
{

// Four 8 x 4 matrices of 32-bit words from shared memory: the lanes 8 m to
// 8 m + 7 give the addresses of the rows of the matrix m, and the lane
// (g, t) receives the word t of the row g of each.
__device__ inline void load_matrices(
	const vector4<float> *row,
	std::uint32_t &m0,
	std::uint32_t &m1,
	std::uint32_t &m2,
	std::uint32_t &m3
) noexcept
{
	const auto address = static_cast<unsigned>(__cvta_generic_to_shared(row));
	asm volatile(
		"ldmatrix.sync.aligned.m8n8.x4.shared.b16 {%0, %1, %2, %3}, [%4];\n"
		: "=r"(m0), "=r"(m1), "=r"(m2), "=r"(m3)
		: "r"(address)
	);
}

__device__ inline void load_matrices(
	const vector4<float> *row,
	std::uint32_t &m0,
	std::uint32_t &m1
) noexcept
{
	const auto address = static_cast<unsigned>(__cvta_generic_to_shared(row));
	asm volatile(
		"ldmatrix.sync.aligned.m8n8.x2.shared.b16 {%0, %1}, [%2];\n"
		: "=r"(m0), "=r"(m1)
		: "r"(address)
	);
}

__device__ inline void multiply_add(
	float (&sums)[4],
	const std::uint32_t (&a)[4],
	const std::uint32_t (&b)[2]
) noexcept
{
	float d0;
	float d1;
	float d2;
	float d3;
	asm volatile(
		"mma.sync.aligned.m16n8k8.row.col.f32.tf32.tf32.f32 "
		"{%0, %1, %2, %3}, {%4, %5, %6, %7}, {%8, %9}, "
		"{%10, %11, %12, %13};\n"
		: "=f"(d0), "=f"(d1), "=f"(d2), "=f"(d3)
		: "r"(a[0]), "r"(a[1]), "r"(a[2]), "r"(a[3]), "r"(b[0]), "r"(b[1]),
			"f"(sums[0]), "f"(sums[1]), "f"(sums[2]), "f"(sums[3])
	);
	sums[0] = d0;
	sums[1] = d1;
	sums[2] = d2;
	sums[3] = d3;
}

// A float as the nearest value of 11 significant bits, which TF32 holds,
// and what that leaves.
__device__ inline void split(
	std::uint32_t bits,
	std::uint32_t &big,
	std::uint32_t &small
) noexcept
{
	big = (bits + 0x1000U) & 0xffffe000U;
	small = __float_as_uint(__uint_as_float(bits) - __uint_as_float(big));
}

// The fragments of a step of 8 real terms (two chunks) for a warp whose
// tile starts at (left0, right0).
template <int Left, int Right, int LeftWarp, int RightWarp>
__device__ inline void load_step(
	const vector4<float> *left,
	const vector4<float> *right,
	int first_chunk,
	int left0,
	int right0,
	std::uint32_t (&a)[LeftWarp / 16][4],
	std::uint32_t (&b)[RightWarp / 8][2]
) noexcept
{
	const auto lane = static_cast<int>(threadIdx.x) & 31;
	const auto matrix = lane >> 3;
	const auto line = lane & 7;
#pragma unroll
	for (int f = 0; f < LeftWarp / 16; ++f)
	{
		load_matrices(
			left + (first_chunk + (matrix >> 1)) * Left + left0 + f * 16
				+ (matrix & 1) * 8 + line,
			a[f][0], a[f][1], a[f][2], a[f][3]
		);
	}
	if constexpr (RightWarp / 8 == 1)
	{
		load_matrices(
			right + (first_chunk + (matrix & 1)) * Right + right0 + line,
			b[0][0], b[0][1]
		);
	}
	else
	{
#pragma unroll
		for (int f = 0; f < RightWarp / 8; f += 2)
		{
			load_matrices(
				right + (first_chunk + (matrix & 1)) * Right + right0
					+ (f + (matrix >> 1)) * 8 + line,
				b[f][0], b[f][1], b[f + 1][0], b[f + 1][1]
			);
		}
	}
}

// A block of LeftWarps x RightWarps warps, each owning LeftWarp x
// RightWarp outputs. The left operand is the shifts' side, or the
// transforms' when Transposed. Mode: tensor_tf32x3 or tensor_tf32.
template <
	int LeftWarp, int RightWarp, int LeftWarps, int RightWarps,
	bool Transposed, int Mode, bool Flushed
>
__global__ void tensor_product_kernel(
	match_case<float> c,
	product_arguments arguments
)
{
	constexpr int Left = LeftWarp * LeftWarps;
	constexpr int Right = RightWarp * RightWarps;
	constexpr int Rows = Transposed ? Right : Left;
	constexpr int Columns = Transposed ? Left : Right;
	constexpr int Chunks = stride_samples / chunk_samples;
	constexpr int left_fragments = LeftWarp / 16;
	constexpr int right_fragments = RightWarp / 8;

	__shared__ vector4<float> row_buffer[Chunks * Rows];
	__shared__ vector4<float> column_buffer[Chunks * Columns];

	const auto row_tile = static_cast<std::int32_t>(blockIdx.y);
	const auto column_tile = static_cast<std::int32_t>(blockIdx.x);
	const auto segment = static_cast<std::int32_t>(blockIdx.z);
	const auto list = get_tile_list(c, row_tile, Rows);
	if (column_tile * Columns >= c.counts[list])
	{
		return;
	}

	constexpr int Threads = 32 * LeftWarps * RightWarps;
	const row_filler<float, Rows, Chunks, Threads> rows(c, row_tile);
	const column_filler<float, Columns, Chunks, Threads> columns(
		c, list, column_tile
	);
	const vector4<float> *left = Transposed ? column_buffer : row_buffer;
	const vector4<float> *right = Transposed ? row_buffer : column_buffer;
	const auto warp = static_cast<int>(threadIdx.x) >> 5;
	const auto lane = static_cast<int>(threadIdx.x) & 31;
	const auto left0 = (warp / RightWarps) * LeftWarp;
	const auto right0 = (warp % RightWarps) * RightWarp;

	float sums[left_fragments][right_fragments][4];
	float rests[left_fragments][right_fragments][4];
	double totals[Flushed ? left_fragments : 1][right_fragments][4];
#pragma unroll
	for (int i = 0; i < left_fragments; ++i)
	{
#pragma unroll
		for (int j = 0; j < right_fragments; ++j)
		{
#pragma unroll
			for (int e = 0; e < 4; ++e)
			{
				sums[i][j][e] = 0.0F;
				rests[i][j][e] = 0.0F;
				if (Flushed)
				{
					totals[i][j][e] = 0.0;
				}
			}
		}
	}

	const auto strides = c.padded_samples / stride_samples;
	const auto first = static_cast<std::int32_t>(
		static_cast<std::int64_t>(strides) * segment / arguments.segments
	);
	const auto last = static_cast<std::int32_t>(
		static_cast<std::int64_t>(strides) * (segment + 1)
		/ arguments.segments
	);
	std::int32_t pending = 0;
	vector4<float> next_rows[
		row_filler<float, Rows, Chunks, Threads>::count
	];
	vector4<float> next_columns[
		column_filler<float, Columns, Chunks, Threads>::count
	];
	if (first < last)
	{
		rows.fetch(next_rows, first * Chunks);
		columns.fetch(next_columns, first * Chunks);
	}
	for (auto stride = first; stride < last; ++stride)
	{
		rows.store(row_buffer, next_rows);
		columns.store(column_buffer, next_columns);
		__syncthreads();
		if (stride + 1 < last)
		{
			rows.fetch(next_rows, (stride + 1) * Chunks);
			columns.fetch(next_columns, (stride + 1) * Chunks);
		}
#pragma unroll
		for (int step = 0; step < Chunks / 2; ++step)
		{
			std::uint32_t a[left_fragments][4];
			std::uint32_t b[right_fragments][2];
			load_step<Left, Right, LeftWarp, RightWarp>(
				left, right, step * 2, left0, right0, a, b
			);
			if constexpr (Mode == tensor_tf32)
			{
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
			else
			{
				std::uint32_t a_small[left_fragments][4];
				std::uint32_t b_small[right_fragments][2];
#pragma unroll
				for (int i = 0; i < left_fragments; ++i)
				{
#pragma unroll
					for (int e = 0; e < 4; ++e)
					{
						split(a[i][e], a[i][e], a_small[i][e]);
					}
				}
#pragma unroll
				for (int j = 0; j < right_fragments; ++j)
				{
#pragma unroll
					for (int e = 0; e < 2; ++e)
					{
						split(b[j][e], b[j][e], b_small[j][e]);
					}
				}
#pragma unroll
				for (int i = 0; i < left_fragments; ++i)
				{
#pragma unroll
					for (int j = 0; j < right_fragments; ++j)
					{
						multiply_add(sums[i][j], a[i], b[j]);
						multiply_add(rests[i][j], a[i], b_small[j]);
						multiply_add(rests[i][j], a_small[i], b[j]);
					}
				}
			}
		}
		__syncthreads();
		if (Flushed && ++pending == arguments.flush)
		{
			pending = 0;
#pragma unroll
			for (int i = 0; i < left_fragments; ++i)
			{
#pragma unroll
				for (int j = 0; j < right_fragments; ++j)
				{
#pragma unroll
					for (int e = 0; e < 4; ++e)
					{
						totals[i][j][e] += static_cast<double>(sums[i][j][e])
							+ static_cast<double>(rests[i][j][e]);
						sums[i][j][e] = 0.0F;
						rests[i][j][e] = 0.0F;
					}
				}
			}
		}
	}

	const auto g = lane >> 2;
	const auto t = lane & 3;
#pragma unroll
	for (int i = 0; i < left_fragments; ++i)
	{
#pragma unroll
		for (int e = 0; e < 4; ++e)
		{
			const auto left_index = left0 + i * 16 + g + (e >> 1) * 8;
#pragma unroll
			for (int j = 0; j < right_fragments; ++j)
			{
				const auto right_index = right0 + j * 8 + 2 * t + (e & 1);
				const auto row = get_tile_row(
					c, row_tile, Rows, Transposed ? right_index : left_index
				);
				const auto r = get_tile_column(
					c, list, column_tile, Columns,
					Transposed ? left_index : right_index
				);
				if (Flushed)
				{
					write_part(
						c, arguments, segment, row, r,
						totals[i][j][e] + static_cast<double>(sums[i][j][e])
							+ static_cast<double>(rests[i][j][e])
					);
				}
				else
				{
					write_part(
						c, arguments, segment, row, r,
						sums[i][j][e] + rests[i][j][e]
					);
				}
			}
		}
	}
}

template <
	int LeftWarp, int RightWarp, int LeftWarps, int RightWarps,
	bool Transposed
>
void launch_shape(
	const match_case<float> &c,
	const product_options &options,
	const product_arguments &arguments,
	cudaStream_t stream
)
{
	constexpr int Left = LeftWarp * LeftWarps;
	constexpr int Right = RightWarp * RightWarps;
	constexpr int Rows = Transposed ? Right : Left;
	constexpr int Columns = Transposed ? Left : Right;
	const dim3 grid(
		static_cast<unsigned>((c.transforms + Columns - 1) / Columns),
		static_cast<unsigned>(
			c.shared_lists != 0
				? (c.images * c.shifts + Rows - 1) / Rows
				: c.images * ((c.shifts + Rows - 1) / Rows)
		),
		static_cast<unsigned>(arguments.segments)
	);
	const unsigned threads = 32 * LeftWarps * RightWarps;
	const bool flushed = options.flush > 0;
	const bool plain = options.tensor == tensor_tf32;
	if (plain && flushed)
	{
		tensor_product_kernel<
			LeftWarp, RightWarp, LeftWarps, RightWarps, Transposed,
			tensor_tf32, true
		><<<grid, threads, 0, stream>>>(c, arguments);
	}
	else if (plain)
	{
		tensor_product_kernel<
			LeftWarp, RightWarp, LeftWarps, RightWarps, Transposed,
			tensor_tf32, false
		><<<grid, threads, 0, stream>>>(c, arguments);
	}
	else if (flushed)
	{
		tensor_product_kernel<
			LeftWarp, RightWarp, LeftWarps, RightWarps, Transposed,
			tensor_tf32x3, true
		><<<grid, threads, 0, stream>>>(c, arguments);
	}
	else
	{
		tensor_product_kernel<
			LeftWarp, RightWarp, LeftWarps, RightWarps, Transposed,
			tensor_tf32x3, false
		><<<grid, threads, 0, stream>>>(c, arguments);
	}
}

// One warp: a 16 x 8 by 8 x 8 product of small integers, the left operand
// loaded by ldmatrix as the kernels load it.
__global__ void unit_test_kernel(float *out)
{
	__shared__ vector4<float> left[2 * 16];
	const auto lane = static_cast<int>(threadIdx.x);
	if (lane < 16)
	{
#pragma unroll
		for (int chunk = 0; chunk < 2; ++chunk)
		{
			const auto k = chunk * 4;
			left[chunk * 16 + lane] = vector4<float>{
				static_cast<float>(lane * 8 + k - 60),
				static_cast<float>(lane * 8 + k + 1 - 60),
				static_cast<float>(lane * 8 + k + 2 - 60),
				static_cast<float>(lane * 8 + k + 3 - 60)
			};
		}
	}
	__syncthreads();
	const auto matrix = lane >> 3;
	const auto line = lane & 7;
	const auto g = lane >> 2;
	const auto t = lane & 3;
	std::uint32_t a[4];
	load_matrices(
		left + (matrix >> 1) * 16 + (matrix & 1) * 8 + line,
		a[0], a[1], a[2], a[3]
	);
	const std::uint32_t b[2] = {
		__float_as_uint(static_cast<float>((t * 3 + g * 5) % 7 - 3)),
		__float_as_uint(static_cast<float>(((t + 4) * 3 + g * 5) % 7 - 3))
	};
	float sums[4] = { 0.0F, 0.0F, 0.0F, 0.0F };
	multiply_add(sums, a, b);
#pragma unroll
	for (int e = 0; e < 4; ++e)
	{
		out[(g + (e >> 1) * 8) * 8 + 2 * t + (e & 1)] = sums[e];
	}
}

} // namespace

bool launch_tensor_product(
	const match_case<float> &c,
	const product_options &options,
	const product_arguments &arguments,
	cudaStream_t stream
)
{
	switch (options.shape)
	{
	case 0:
		launch_shape<32, 8, 4, 1, true>(c, options, arguments, stream);
		return true;
	case 1:
		launch_shape<32, 32, 1, 4, false>(c, options, arguments, stream);
		return true;
	case 2:
		launch_shape<64, 32, 1, 4, false>(c, options, arguments, stream);
		return true;
	case 3:
		launch_shape<64, 32, 2, 2, false>(c, options, arguments, stream);
		return true;
	case 4:
		launch_shape<64, 32, 4, 2, false>(c, options, arguments, stream);
		return true;
	default:
		return false;
	}
}

bool test_tf32_unit(cudaStream_t stream)
{
	float *device = nullptr;
	SPIKE_CHECK(cudaMalloc(&device, 128 * sizeof(float)));
	unit_test_kernel<<<1, 32, 0, stream>>>(device);
	float got[128];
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
	for (int row = 0; row < 16; ++row)
	{
		for (int n = 0; n < 8; ++n)
		{
			float expected = 0.0F;
			for (int k = 0; k < 8; ++k)
			{
				expected += static_cast<float>(row * 8 + k - 60)
					* static_cast<float>((k * 3 + n * 5) % 7 - 3);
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
