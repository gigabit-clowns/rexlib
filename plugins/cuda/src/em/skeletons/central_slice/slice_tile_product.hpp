// SPDX-License-Identifier: GPL-3.0-only

#pragma once

/**
 * @file
 * @brief The inner product of a tile of a slice matching: the piece of the
 * product kernel that another kind of core would replace.
 *
 * Device code: only a file that nvcc compiles includes it.
 */

#include <cstdint>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Two complex samples, as the product loads them: real and
 * imaginary parts of the first and then of the second.
 */
template <typename T>
struct alignas(16) sample_pair
{
	T x;
	T y;
	T z;
	T w;
};

/**
 * @brief The products of the rows and the columns of a tile on CUDA cores:
 * for each pair, the sum over the samples of Re(conj(column) row).
 *
 * A block of GroupsA * GroupsB threads owns Rows x Columns sums. The
 * thread (a, b) owns those of the rows a + GroupsA i and of the columns
 * b + GroupsB j, in registers, and adds to them the samples of a stride at
 * a time, which the block lays in shared memory as [chunk][row] and
 * [chunk][column], a chunk being a sample_pair. A sum takes its terms in
 * the order of the samples, in T.
 *
 * What a product on other cores would keep is this interface: the shape,
 * add() over a stride in shared memory, and the sum of each pair a thread
 * owns.
 *
 * @tparam T The real type of the samples.
 * @tparam Rows The rows of the tile.
 * @tparam Columns The columns of the tile.
 * @tparam GroupsA The threads that share the rows. It divides Rows.
 * @tparam GroupsB The threads that share the columns. It divides Columns.
 * @tparam Chunks The chunks of a stride.
 */
template <
	typename T,
	int Rows,
	int Columns,
	int GroupsA,
	int GroupsB,
	int Chunks
>
class core_tile_product
{
public:
	using real_type = T;

	static constexpr int rows = Rows;
	static constexpr int columns = Columns;
	static constexpr int chunks = Chunks;
	static constexpr int threads = GroupsA * GroupsB;
	/// The rows and the columns a thread owns.
	static constexpr int own_rows = Rows / GroupsA;
	static constexpr int own_columns = Columns / GroupsB;

	__device__ core_tile_product() noexcept
		: m_a(static_cast<int>(threadIdx.x) % GroupsA)
		, m_b(static_cast<int>(threadIdx.x) / GroupsA)
	{
#pragma unroll
		for (int i = 0; i < own_rows; ++i)
		{
#pragma unroll
			for (int j = 0; j < own_columns; ++j)
			{
				m_sums[i][j] = T(0);
			}
		}
	}

	/// Add the samples of a stride to the sums of the thread.
	__device__ void add(
		const sample_pair<T> *left,
		const sample_pair<T> *right
	) noexcept
	{
#pragma unroll
		for (int chunk = 0; chunk < Chunks; ++chunk)
		{
			sample_pair<T> mine[own_rows];
#pragma unroll
			for (int i = 0; i < own_rows; ++i)
			{
				mine[i] = left[chunk * Rows + m_a + GroupsA * i];
			}
#pragma unroll
			for (int j = 0; j < own_columns; ++j)
			{
				const auto other = right[chunk * Columns + m_b + GroupsB * j];
#pragma unroll
				for (int i = 0; i < own_rows; ++i)
				{
					auto sum = m_sums[i][j];
					sum += mine[i].x * other.x;
					sum += mine[i].y * other.y;
					sum += mine[i].z * other.z;
					sum += mine[i].w * other.w;
					m_sums[i][j] = sum;
				}
			}
		}
	}

	/// The row of the tile of an own row of the thread.
	__device__ int get_row(int i) const noexcept
	{
		return m_a + GroupsA * i;
	}

	/// The column of the tile of an own column of the thread.
	__device__ int get_column(int j) const noexcept
	{
		return m_b + GroupsB * j;
	}

	/// The sum of a pair the thread owns.
	__device__ T get_sum(int i, int j) const noexcept
	{
		return m_sums[i][j];
	}

private:
	T m_sums[own_rows][own_columns];
	int m_a;
	int m_b;
};

} // namespace cuda
} // namespace rexlib
