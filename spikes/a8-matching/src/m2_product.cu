// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike, M2: the cross terms as a two-stage product on CUDA cores.

#include "product.cuh"

namespace spike
{

namespace
{

// How a thread accumulates: in the type of the case; in that type, moved
// to a double every so many strides; or with the products in double.
enum accumulation : int
{
	accumulate_plain = 0,
	accumulate_flushed = 1,
	accumulate_double = 2
};

template <typename T, int Accumulation>
struct part_of
{
	using type = double;
};

template <typename T>
struct part_of<T, accumulate_plain>
{
	using type = T;
};

// A block of GroupsA * GroupsB threads owns Rows x Columns outputs. The
// thread (a, b) owns the rows a + GroupsA j and the columns b + GroupsB j,
// in registers.
template <
	typename T, int Rows, int Columns, int GroupsA, int GroupsB, int Chunks,
	int Accumulation
>
__global__ void product_kernel(match_case<T> c, product_arguments arguments)
{
	constexpr int own_rows = Rows / GroupsA;
	constexpr int own_columns = Columns / GroupsB;
	using part = typename part_of<T, Accumulation>::type;
	using term = typename part_of<
		T, Accumulation == accumulate_double
			? accumulate_double : accumulate_plain
	>::type;

	__shared__ vector4<T> left[Chunks * Rows];
	__shared__ vector4<T> right[Chunks * Columns];

	const auto row_tile = static_cast<std::int32_t>(blockIdx.y);
	const auto column_tile = static_cast<std::int32_t>(blockIdx.x);
	const auto segment = static_cast<std::int32_t>(blockIdx.z);
	const auto list = get_tile_list(c, row_tile, Rows);
	if (column_tile * Columns >= c.counts[list])
	{
		return;
	}

	constexpr int Threads = GroupsA * GroupsB;
	const row_filler<T, Rows, Chunks, Threads> rows(c, row_tile);
	const column_filler<T, Columns, Chunks, Threads> columns(
		c, list, column_tile
	);
	const auto a = static_cast<int>(threadIdx.x) % GroupsA;
	const auto b = static_cast<int>(threadIdx.x) / GroupsA;

	term sums[own_rows][own_columns];
	part totals[own_rows][own_columns];
#pragma unroll
	for (int i = 0; i < own_rows; ++i)
	{
#pragma unroll
		for (int j = 0; j < own_columns; ++j)
		{
			sums[i][j] = term(0);
			totals[i][j] = part(0);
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
	std::int32_t pending = 0;
	vector4<T> next_rows[row_filler<T, Rows, Chunks, Threads>::count];
	vector4<T> next_columns[
		column_filler<T, Columns, Chunks, Threads>::count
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
			vector4<T> mine[own_rows];
#pragma unroll
			for (int i = 0; i < own_rows; ++i)
			{
				mine[i] = left[chunk * Rows + a + GroupsA * i];
			}
#pragma unroll
			for (int j = 0; j < own_columns; ++j)
			{
				const auto other = right[chunk * Columns + b + GroupsB * j];
#pragma unroll
				for (int i = 0; i < own_rows; ++i)
				{
					auto sum = sums[i][j];
					sum += static_cast<term>(mine[i].x)
						* static_cast<term>(other.x);
					sum += static_cast<term>(mine[i].y)
						* static_cast<term>(other.y);
					sum += static_cast<term>(mine[i].z)
						* static_cast<term>(other.z);
					sum += static_cast<term>(mine[i].w)
						* static_cast<term>(other.w);
					sums[i][j] = sum;
				}
			}
		}
		__syncthreads();
		if (Accumulation == accumulate_flushed
			&& ++pending == arguments.flush)
		{
			pending = 0;
#pragma unroll
			for (int i = 0; i < own_rows; ++i)
			{
#pragma unroll
				for (int j = 0; j < own_columns; ++j)
				{
					totals[i][j] += static_cast<part>(sums[i][j]);
					sums[i][j] = term(0);
				}
			}
		}
	}

#pragma unroll
	for (int i = 0; i < own_rows; ++i)
	{
		const auto row = get_tile_row(c, row_tile, Rows, a + GroupsA * i);
#pragma unroll
		for (int j = 0; j < own_columns; ++j)
		{
			const auto r = get_tile_column(
				c, list, column_tile, Columns, b + GroupsB * j
			);
			write_part(
				c, arguments, segment, row, r,
				static_cast<part>(totals[i][j] + static_cast<part>(sums[i][j]))
			);
		}
	}
}

template <
	typename T, int Rows, int Columns, int GroupsA, int GroupsB, int Chunks
>
void launch_shape(
	const match_case<T> &c,
	const product_arguments &arguments,
	int accumulate,
	cudaStream_t stream
)
{
	const dim3 grid(
		static_cast<unsigned>((c.transforms + Columns - 1) / Columns),
		static_cast<unsigned>(
			c.shared_lists != 0
				? (c.images * c.shifts + Rows - 1) / Rows
				: c.images * ((c.shifts + Rows - 1) / Rows)
		),
		static_cast<unsigned>(arguments.segments)
	);
	const unsigned threads = GroupsA * GroupsB;
	if (accumulate == accumulate_plain)
	{
		product_kernel<
			T, Rows, Columns, GroupsA, GroupsB, Chunks, accumulate_plain
		><<<grid, threads, 0, stream>>>(c, arguments);
	}
	else if (accumulate == accumulate_flushed)
	{
		product_kernel<
			T, Rows, Columns, GroupsA, GroupsB, Chunks, accumulate_flushed
		><<<grid, threads, 0, stream>>>(c, arguments);
	}
	else
	{
		product_kernel<
			T, Rows, Columns, GroupsA, GroupsB, Chunks, accumulate_double
		><<<grid, threads, 0, stream>>>(c, arguments);
	}
}

int get_accumulation(const product_options &options, bool double_case)
{
	if (double_case)
	{
		return accumulate_plain;
	}
	if (options.double_products)
	{
		return accumulate_double;
	}
	return options.flush > 0 ? accumulate_flushed : accumulate_plain;
}

bool launch_cores(
	const match_case<float> &c,
	const product_options &options,
	const product_arguments &arguments,
	cudaStream_t stream
)
{
	const auto accumulate = get_accumulation(options, false);
	switch (options.shape)
	{
	case 0:
		launch_shape<float, 8, 128, 4, 32, 8>(c, arguments, accumulate, stream);
		return true;
	case 1:
		launch_shape<float, 32, 128, 8, 16, 8>(
			c, arguments, accumulate, stream);
		return true;
	case 2:
		launch_shape<float, 64, 128, 8, 16, 8>(
			c, arguments, accumulate, stream);
		return true;
	case 3:
		launch_shape<float, 128, 64, 16, 8, 8>(
			c, arguments, accumulate, stream);
		return true;
	case 4:
		launch_shape<float, 256, 64, 32, 8, 8>(
			c, arguments, accumulate, stream);
		return true;
	default:
		return false;
	}
}

bool launch_cores(
	const match_case<double> &c,
	const product_options &,
	const product_arguments &arguments,
	cudaStream_t stream
)
{
	launch_shape<double, 32, 64, 16, 8, 4>(
		c, arguments, accumulate_plain, stream);
	return true;
}

bool launch_tensor(
	const match_case<float> &c,
	const product_options &options,
	const product_arguments &arguments,
	cudaStream_t stream
)
{
	return options.tensor != tensor_f64
		&& launch_tensor_product(c, options, arguments, stream);
}

bool launch_tensor(
	const match_case<double> &c,
	const product_options &options,
	const product_arguments &arguments,
	cudaStream_t stream
)
{
	return options.tensor == tensor_f64
		&& launch_double_tensor_product(c, options, arguments, stream);
}

} // namespace

template <typename T>
bool has_double_parts(const product_options &options)
{
	return sizeof(T) == sizeof(double) || options.flush > 0
		|| options.double_products;
}

template <typename T>
bool launch_product(
	const match_case<T> &c,
	const product_options &options,
	void *parts,
	cudaStream_t stream
)
{
	const product_arguments arguments{
		parts, options.segments, options.flush, options.atomic ? 1 : 0
	};
	if (options.atomic)
	{
		const auto bytes = static_cast<std::size_t>(c.images) * c.transforms
			* c.shifts
			* (has_double_parts<T>(options) ? sizeof(double) : sizeof(T));
		SPIKE_CHECK(cudaMemsetAsync(parts, 0, bytes, stream));
	}
	const auto launched = options.tensor == tensor_none
		? launch_cores(c, options, arguments, stream)
		: launch_tensor(c, options, arguments, stream);
	SPIKE_CHECK(cudaGetLastError());
	return launched;
}

template bool has_double_parts<float>(const product_options &);
template bool has_double_parts<double>(const product_options &);
template bool launch_product<float>(
	const match_case<float> &, const product_options &, void *, cudaStream_t);
template bool launch_product<double>(
	const match_case<double> &, const product_options &, void *,
	cudaStream_t);

bool has_tensor_unit(int mode)
{
#ifdef SPIKE_HAS_TF32_MMA
	if (mode == tensor_tf32x3 || mode == tensor_tf32)
	{
		return true;
	}
#endif
#ifdef SPIKE_HAS_F64_MMA
	if (mode == tensor_f64)
	{
		return true;
	}
#endif
	return mode == tensor_none;
}

bool test_tensor_unit(int mode, cudaStream_t stream)
{
	if (!has_tensor_unit(mode))
	{
		return false;
	}
#ifdef SPIKE_HAS_TF32_MMA
	if (mode == tensor_tf32x3 || mode == tensor_tf32)
	{
		return test_tf32_unit(stream);
	}
#endif
#ifdef SPIKE_HAS_F64_MMA
	if (mode == tensor_f64)
	{
		return test_f64_unit(stream);
	}
#endif
	(void)stream;
	return true;
}

#ifndef SPIKE_HAS_TF32_MMA
bool launch_tensor_product(
	const match_case<float> &,
	const product_options &,
	const product_arguments &,
	cudaStream_t
)
{
	return false;
}
#endif

#ifndef SPIKE_HAS_F64_MMA
bool launch_double_tensor_product(
	const match_case<double> &,
	const product_options &,
	const product_arguments &,
	cudaStream_t
)
{
	return false;
}
#endif

} // namespace spike
