// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP4 spike: what the two-stage products share. A block owns a tile of
// (shifts of images) x (live transforms) and a part of the samples, which
// it walks in strides; each stride is laid in shared memory as
// [chunk][row] and [chunk][column], a chunk being two complex samples.

#pragma once

#include "spike.hpp"

namespace spike
{

struct product_arguments
{
	void *parts;
	std::int32_t segments;
	std::int32_t flush;
	std::int32_t atomic;
};

// The rows of a tile. With shared lists a row is any (image, shift);
// otherwise the rows of a tile are shifts of one image.
template <typename T>
__device__ inline std::int32_t get_row_tiles(
	const match_case<T> &c,
	std::int32_t rows
) noexcept
{
	return c.shared_lists != 0
		? (c.images * c.shifts + rows - 1) / rows
		: c.images * ((c.shifts + rows - 1) / rows);
}

struct tile_row
{
	std::int32_t image;
	std::int32_t shift; // negative past the last row
};

template <typename T>
__device__ inline tile_row get_tile_row(
	const match_case<T> &c,
	std::int32_t tile,
	std::int32_t rows,
	std::int32_t local
) noexcept
{
	tile_row row;
	if (c.shared_lists != 0)
	{
		const auto index = tile * rows + local;
		row.image = index / c.shifts;
		row.shift = index % c.shifts;
		if (row.image >= c.images)
		{
			row.image = 0;
			row.shift = -1;
		}
	}
	else
	{
		const auto per_image = (c.shifts + rows - 1) / rows;
		row.image = tile / per_image;
		row.shift = (tile % per_image) * rows + local;
		if (row.shift >= c.shifts)
		{
			row.shift = -1;
		}
	}
	return row;
}

// The image whose list of live transforms a tile takes.
template <typename T>
__device__ inline std::int32_t get_tile_list(
	const match_case<T> &c,
	std::int32_t tile,
	std::int32_t rows
) noexcept
{
	return c.shared_lists != 0
		? 0 : tile / ((c.shifts + rows - 1) / rows);
}

// The transform of a column of a tile, negative past the last live one.
template <typename T>
__device__ inline std::int32_t get_tile_column(
	const match_case<T> &c,
	std::int32_t list,
	std::int32_t tile,
	std::int32_t columns,
	std::int32_t local
) noexcept
{
	const auto position = tile * columns + local;
	return position < c.counts[list]
		? c.lists[list * c.transforms + position] : -1;
}

// Q p of the rows of a tile for the chunks of a stride. Each thread
// fetches the elements of the row tid % Rows, which it resolved once, into
// registers, and stores them in shared memory later: the fetch of a
// stride is issued before the products of the one before it.
template <typename T, int Rows, int Chunks, int Threads>
struct row_filler
{
	static constexpr int count = (Chunks * Rows + Threads - 1) / Threads;
	static constexpr int step = Threads / Rows;

	// q is the row of Q p itself, and p null, when the case keeps Q p.
	const vector4<T> *q;
	const vector4<T> *p;

	__device__ row_filler(
		const match_case<T> &c,
		std::int32_t tile
	) noexcept
		: q(nullptr), p(nullptr)
	{
		const auto row = get_tile_row(c, tile, Rows, threadIdx.x % Rows);
		if (row.shift >= 0)
		{
			const auto samples = static_cast<std::size_t>(c.padded_samples);
			if (c.shifted != nullptr)
			{
				q = reinterpret_cast<const vector4<T> *>(
					c.shifted
						+ (static_cast<std::size_t>(row.image) * c.shifts
							+ row.shift) * samples * 2
				);
			}
			else
			{
				q = reinterpret_cast<const vector4<T> *>(
					c.q + row.image * samples * 2
				);
				p = reinterpret_cast<const vector4<T> *>(
					c.phases + row.shift * samples * 2
				);
			}
		}
	}

	__device__ void fetch(
		vector4<T> (&values)[count],
		std::int32_t first
	) const noexcept
	{
#pragma unroll
		for (int e = 0; e < count; ++e)
		{
			const auto chunk = static_cast<int>(threadIdx.x) / Rows + e * step;
			values[e] = vector4<T>{ T(0), T(0), T(0), T(0) };
			if (q != nullptr && chunk < Chunks)
			{
				const auto a = q[first + chunk];
				if (p == nullptr)
				{
					values[e] = a;
				}
				else
				{
					const auto b = p[first + chunk];
					values[e].x = a.x * b.x - a.y * b.y;
					values[e].y = a.x * b.y + a.y * b.x;
					values[e].z = a.z * b.z - a.w * b.w;
					values[e].w = a.z * b.w + a.w * b.z;
				}
			}
		}
	}

	__device__ void store(
		vector4<T> *buffer,
		const vector4<T> (&values)[count]
	) const noexcept
	{
#pragma unroll
		for (int e = 0; e < count; ++e)
		{
			const auto chunk = static_cast<int>(threadIdx.x) / Rows + e * step;
			if (chunk < Chunks)
			{
				buffer[chunk * Rows + threadIdx.x % Rows] = values[e];
			}
		}
	}
};

// The slices of the columns of a tile for the chunks of a stride, fetched
// and stored as the rows.
template <typename T, int Columns, int Chunks, int Threads>
struct column_filler
{
	static constexpr int count = (Chunks * Columns + Threads - 1) / Threads;
	static constexpr int step = Threads / Columns;

	const vector4<T> *s;

	__device__ column_filler(
		const match_case<T> &c,
		std::int32_t list,
		std::int32_t tile
	) noexcept
		: s(nullptr)
	{
		const auto r =
			get_tile_column(c, list, tile, Columns, threadIdx.x % Columns);
		if (r >= 0)
		{
			s = reinterpret_cast<const vector4<T> *>(
				c.slice_values
					+ r * static_cast<std::size_t>(c.padded_samples) * 2
			);
		}
	}

	__device__ void fetch(
		vector4<T> (&values)[count],
		std::int32_t first
	) const noexcept
	{
#pragma unroll
		for (int e = 0; e < count; ++e)
		{
			const auto chunk =
				static_cast<int>(threadIdx.x) / Columns + e * step;
			values[e] = s != nullptr && chunk < Chunks
				? s[first + chunk] : vector4<T>{ T(0), T(0), T(0), T(0) };
		}
	}

	__device__ void store(
		vector4<T> *buffer,
		const vector4<T> (&values)[count]
	) const noexcept
	{
#pragma unroll
		for (int e = 0; e < count; ++e)
		{
			const auto chunk =
				static_cast<int>(threadIdx.x) / Columns + e * step;
			if (chunk < Chunks)
			{
				buffer[chunk * Columns + threadIdx.x % Columns] = values[e];
			}
		}
	}
};

// Where the part of a hypothesis goes.
template <typename T, typename Part>
__device__ inline void write_part(
	const match_case<T> &c,
	const product_arguments &arguments,
	std::int32_t segment,
	const tile_row &row,
	std::int32_t r,
	Part value
) noexcept
{
	if (row.shift >= 0 && r >= 0)
	{
		const auto plane = arguments.atomic != 0 ? 0 : segment;
		const auto out = static_cast<Part *>(arguments.parts)
			+ ((static_cast<std::size_t>(plane) * c.images + row.image)
				* c.transforms + r) * c.shifts + row.shift;
		if (arguments.atomic != 0)
		{
			atomicAdd(out, value);
		}
		else
		{
			*out = value;
		}
	}
}

// The tensor-core products, each in its own unit. False when the unit is
// not built or does not take the options.
bool launch_tensor_product(
	const match_case<float> &c,
	const product_options &options,
	const product_arguments &arguments,
	cudaStream_t stream
);
bool launch_double_tensor_product(
	const match_case<double> &c,
	const product_options &options,
	const product_arguments &arguments,
	cudaStream_t stream
);

bool test_tf32_unit(cudaStream_t stream);
bool test_f64_unit(cudaStream_t stream);

} // namespace spike
