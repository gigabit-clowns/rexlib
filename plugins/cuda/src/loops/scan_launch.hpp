// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "elementwise_launch.hpp"
#include "flat_layout.hpp"
#include "reduction_launch.hpp"
#include "scan_pass.hpp"

#include "../config.hpp"
#include "../hardware/error.hpp"
#include "../numerical/load_store.hpp"

#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>

#include <cub/block/block_scan.cuh>
#include <cub/util_ptx.cuh>
#include <cub/warp/warp_scan.cuh>

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The memory a scan pass reads and writes.
 */
struct scan_pointers
{
	/// The start of the buffer of the output.
	char *output;

	/// The start of the buffer of the input.
	const char *input;

	/// The accumulators of every line and chunk, one slot per line and
	/// chunk, line by line.
	void *scratch;
};

/**
 * @brief The elements of one line of the operands: lifted from the input
 * and stored into the output.
 *
 * @tparam Reducer The reducer.
 * @tparam Accumulator Its accumulator, the compute type of the output.
 * @tparam Out The storage type of the output.
 * @tparam In The storage type of the input.
 */
template <typename Reducer, typename Accumulator, typename Out, typename In>
class operand_line
{
public:
	__device__ operand_line(
		const Reducer &reducer,
		const scan_pointers &pointers,
		const std::array<std::int64_t, 2> &offsets,
		const std::array<std::int64_t, 2> &axis_strides,
		std::uint64_t /*line*/,
		std::uint64_t /*length*/
	) noexcept
		: m_reducer(reducer)
		, m_output(pointers.output + offsets[0])
		, m_input(pointers.input + offsets[1])
		, m_output_stride(axis_strides[0])
		, m_input_stride(axis_strides[1])
	{
	}

	/// The accumulator of element @p index alone.
	__device__ Accumulator lift(std::uint64_t index) const noexcept
	{
		return m_reducer.template lift<Accumulator>(load(locate_input(index)));
	}

	/// The accumulator of the elements before @p index and of it.
	__device__ Accumulator accumulate(
		const Accumulator &accumulator,
		std::uint64_t index
	) const noexcept
	{
		return portable::accumulate(
			m_reducer,
			accumulator,
			load(locate_input(index))
		);
	}

	/// Store the accumulator of the elements up to @p index as its result.
	__device__ void put(
		std::uint64_t index,
		const Accumulator &accumulator
	) const noexcept
	{
		store(
			reinterpret_cast<Out*>(
				m_output + static_cast<std::int64_t>(index) * m_output_stride
			),
			accumulator
		);
	}

private:
	const Reducer &m_reducer;
	char *m_output;
	const char *m_input;
	std::int64_t m_output_stride;
	std::int64_t m_input_stride;

	__device__ const In* locate_input(std::uint64_t index) const noexcept
	{
		return reinterpret_cast<const In*>(
			m_input + static_cast<std::int64_t>(index) * m_input_stride
		);
	}
};

/**
 * @brief The accumulators of one line in scratch, scanned in place.
 *
 * @tparam Reducer The reducer.
 * @tparam Accumulator Its accumulator.
 */
template <typename Reducer, typename Accumulator>
class scratch_line
{
public:
	__device__ scratch_line(
		const Reducer &reducer,
		const scan_pointers &pointers,
		const std::array<std::int64_t, 2>& /*offsets*/,
		const std::array<std::int64_t, 2>& /*axis_strides*/,
		std::uint64_t line,
		std::uint64_t length
	) noexcept
		: m_reducer(reducer)
		, m_slots(static_cast<Accumulator*>(pointers.scratch) + line * length)
	{
	}

	__device__ Accumulator lift(std::uint64_t index) const noexcept
	{
		return m_slots[index];
	}

	__device__ Accumulator accumulate(
		const Accumulator &accumulator,
		std::uint64_t index
	) const noexcept
	{
		return m_reducer.merge(accumulator, m_slots[index]);
	}

	__device__ void put(
		std::uint64_t index,
		const Accumulator &accumulator
	) const noexcept
	{
		m_slots[index] = accumulator;
	}

private:
	const Reducer &m_reducer;
	Accumulator *m_slots;
};

/**
 * @brief Scan a tile of the elements of a line, held one per row: each row
 * ends with the merge of the elements of the rows up to it.
 *
 * Rows past the valid ones hold a copy of a valid element: they come after
 * every valid row, so no valid row merges them.
 *
 * @tparam Reducer The reducer.
 * @tparam Accumulator Its accumulator.
 * @tparam Rows Threads of each line: 32 or the block.
 */
template <typename Reducer, typename Accumulator, unsigned Rows>
struct row_scan;

/// The rows of a line are a warp, scanned with CUB's warp scan.
template <typename Reducer, typename Accumulator>
struct row_scan<Reducer, Accumulator, 32>
{
	/// The inclusive merge of the rows up to this one.
	__device__ static Accumulator scan(
		const Reducer &reducer,
		const Accumulator &value,
		unsigned lane
	) noexcept
	{
		using warp_scan = cub::WarpScan<Accumulator>;
		__shared__ typename warp_scan::TempStorage
			storage[REXLIB_CUDA_BLOCK_SIZE / 32];

		Accumulator result;
		warp_scan(storage[lane]).InclusiveScan(
			value,
			result,
			reducer_merge<Reducer>{ reducer }
		);
		__syncwarp();
		return result;
	}

	/// The value of one row, in every row.
	__device__ static Accumulator broadcast(
		const Accumulator &value,
		unsigned row,
		unsigned /*lane*/
	) noexcept
	{
		return cub::ShuffleIndex<32>(
			value,
			static_cast<int>(row),
			0xffffffffU
		);
	}
};

/// The rows of a line are the block, scanned with CUB's block scan by
/// warps.
template <typename Reducer, typename Accumulator>
struct row_scan<Reducer, Accumulator, REXLIB_CUDA_BLOCK_SIZE>
{
	__device__ static Accumulator scan(
		const Reducer &reducer,
		const Accumulator &value,
		unsigned /*lane*/
	) noexcept
	{
		using block_scan = cub::BlockScan<
			Accumulator,
			REXLIB_CUDA_BLOCK_SIZE,
			cub::BLOCK_SCAN_WARP_SCANS
		>;
		__shared__ typename block_scan::TempStorage storage;

		Accumulator result;
		block_scan(storage).InclusiveScan(
			value,
			result,
			reducer_merge<Reducer>{ reducer }
		);
		__syncthreads();
		return result;
	}

	__device__ static Accumulator broadcast(
		const Accumulator &value,
		unsigned row,
		unsigned /*lane*/
	) noexcept
	{
		__shared__ alignas(Accumulator) unsigned char
			storage[sizeof(Accumulator)];
		auto *const slot = reinterpret_cast<Accumulator*>(storage);

		if (threadIdx.x == row)
		{
			*slot = value;
		}
		__syncthreads();
		const auto result = *slot;
		__syncthreads();
		return result;
	}
};

/**
 * @brief Scan one chunk of a line.
 *
 * Several rows go through the chunk a tile of `Rows` elements at a time:
 * each row lifts its element, the tile is scanned (@ref row_scan), and
 * every element after the first tile is merged after the last element of
 * the tile before it.
 *
 * @tparam Reducer The reducer.
 * @tparam Accumulator Its accumulator.
 * @tparam Rows Threads of each line: 1, 32 or the block.
 */
template <typename Reducer, typename Accumulator, unsigned Rows>
struct chunk_scan
{
	/**
	 * @brief Scan the elements of a chunk.
	 *
	 * @param reducer The reducer.
	 * @param line The elements of the line.
	 * @param begin The first element of the chunk.
	 * @param end The element after the last of the chunk, past @p begin.
	 * @param row The row of the thread.
	 * @param lane The line of the thread within its block.
	 * @param is_seeded Whether @p seed holds the accumulator of the
	 * elements before the chunk.
	 * @param seed The accumulator of the elements before the chunk.
	 */
	template <typename Line>
	__device__ static void scan(
		const Reducer &reducer,
		const Line &line,
		std::uint64_t begin,
		std::uint64_t end,
		unsigned row,
		unsigned lane,
		bool is_seeded,
		Accumulator seed
	) noexcept
	{
		using scan_type = row_scan<Reducer, Accumulator, Rows>;

		for (auto first = begin; first < end; first += Rows)
		{
			const auto valid_rows =
				end - first < Rows ? static_cast<unsigned>(end - first) : Rows;
			const bool is_valid = row < valid_rows;
			const auto value = line.lift(first + (is_valid ? row : 0));

			auto result = scan_type::scan(reducer, value, lane);
			if (is_seeded)
			{
				result = reducer.merge(seed, result);
			}
			if (is_valid)
			{
				line.put(first + row, result);
			}
			seed = scan_type::broadcast(result, valid_rows - 1, lane);
			is_seeded = true;
		}
	}
};

/// One row scans its chunk in order, each element folded after the one
/// before it.
template <typename Reducer, typename Accumulator>
struct chunk_scan<Reducer, Accumulator, 1>
{
	template <typename Line>
	__device__ static void scan(
		const Reducer& /*reducer*/,
		const Line &line,
		std::uint64_t begin,
		std::uint64_t end,
		unsigned /*row*/,
		unsigned /*lane*/,
		bool is_seeded,
		const Accumulator &seed
	) noexcept
	{
		auto accumulator = is_seeded
			? line.accumulate(seed, begin)
			: line.lift(begin);
		line.put(begin, accumulator);
		for (auto index = begin + 1; index < end; ++index)
		{
			accumulator = line.accumulate(accumulator, index);
			line.put(index, accumulator);
		}
	}
};

/**
 * @brief Scan the work items of a scan pass.
 *
 * Each block takes whole work items, a grid-stride loop over them: one
 * chunk of the lines of a tile. The rows of a line scan its chunk
 * (@ref chunk_scan), starting, when the pass is seeded, from the
 * accumulator scratch holds for the chunk before it.
 *
 * @tparam Reducer The reducer.
 * @tparam Rows Threads of each line: 1, 32 or the block.
 * @tparam Line The elements of a line: @ref operand_line or
 * @ref scratch_line.
 * @tparam Accumulator The accumulator of the reducer.
 * @param reducer The reducer.
 * @param pass The pass.
 * @param lines Where the first element of each line is: of the output, then
 * of the input.
 * @param axis_strides The strides of the output and the input along the
 * axis, in bytes.
 * @param pointers The memory of the pass.
 */
template <
	typename Reducer,
	unsigned Rows,
	typename Line,
	typename Accumulator
>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE) scan_kernel(
	Reducer reducer,
	scan_pass pass,
	flat_layout<2> lines,
	std::array<std::int64_t, 2> axis_strides,
	scan_pointers pointers
)
{
	static_assert(
		REXLIB_CUDA_BLOCK_SIZE % Rows == 0,
		"The rows must divide the block."
	);
	constexpr std::uint64_t lanes = REXLIB_CUDA_BLOCK_SIZE / Rows;
	const unsigned lane = threadIdx.x / Rows;
	const unsigned row = threadIdx.x % Rows;
	const auto *const seeds = static_cast<const Accumulator*>(pointers.scratch);

	const auto tile_count = (pass.line_count + lanes - 1) / lanes;
	const auto item_count = tile_count * pass.chunk_count;
	for (auto item = std::uint64_t(blockIdx.x); item < item_count;
		item += gridDim.x)
	{
		const auto tile = item / pass.chunk_count;
		const auto chunk = item % pass.chunk_count;
		const auto line_index = tile * lanes + lane;
		const auto begin = chunk * pass.chunk_size;
		const auto end = begin + pass.chunk_size < pass.length
			? begin + pass.chunk_size
			: pass.length;
		if (line_index >= pass.line_count || begin >= end)
		{
			continue;
		}

		const Line line(
			reducer,
			pointers,
			locate(lines, line_index),
			axis_strides,
			line_index,
			pass.length
		);
		const bool is_seeded = pass.seeded && chunk != 0;
		chunk_scan<Reducer, Accumulator, Rows>::scan(
			reducer,
			line,
			begin,
			end,
			row,
			lane,
			is_seeded,
			is_seeded
				? seeds[line_index * pass.chunk_count + chunk - 1]
				: Accumulator()
		);
	}
}

/**
 * @brief Launch the kernel of a scan pass over the elements of one kind of
 * line, with as many rows as the pass says.
 *
 * @tparam Reducer The reducer.
 * @tparam Line The elements of a line.
 * @tparam Accumulator The accumulator of the reducer.
 */
template <typename Reducer, typename Line, typename Accumulator>
void launch_scan_kernel(
	cudaStream_t stream,
	unsigned grid_size,
	const scan_pass &pass,
	const flat_layout<2> &lines,
	const std::array<std::int64_t, 2> &axis_strides,
	const scan_pointers &pointers
)
{
	const Reducer reducer = Reducer();
	if (pass.rows == 1)
	{
		scan_kernel<Reducer, 1, Line, Accumulator>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, lines, axis_strides, pointers
			);
	}
	else if (pass.rows == 32)
	{
		scan_kernel<Reducer, 32, Line, Accumulator>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, lines, axis_strides, pointers
			);
	}
	else
	{
		scan_kernel<Reducer, REXLIB_CUDA_BLOCK_SIZE, Line, Accumulator>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, lines, axis_strides, pointers
			);
	}
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

/**
 * @brief Launch a scan pass with a portable reducer over operands of given
 * storage types.
 *
 * A @ref scan_launch_signature.
 *
 * @tparam Reducer The reducer, default constructible. Its accumulator is
 * the compute type of the output.
 * @tparam Out The storage type of the output.
 * @tparam In The storage type of the input.
 */
template <typename Reducer, typename Out, typename In>
void launch_reducer_scan(
	cudaStream_t stream,
	unsigned grid_size,
	const scan_pass &pass,
	const flat_layout<2> &lines,
	const std::array<std::int64_t, 2> &axis_strides,
	void *output,
	const void *input,
	void *scratch
)
{
	using accumulator_type = reduction_accumulator_t<Reducer, Out, In>;
	static_assert(
		std::is_same<accumulator_type, compute_type_t<Out>>::value,
		"A scan stores every accumulator as an element of the output."
	);
	static_assert(
		sizeof(Reducer) + sizeof(scan_pass) + sizeof(lines) +
			sizeof(axis_strides) + sizeof(scan_pointers) <=
			max_kernel_parameter_size,
		"The parameters of the kernel are larger than a kernel can take."
	);

	if (grid_size == 0)
	{
		return;
	}

	scan_pointers pointers{};
	pointers.output = static_cast<char*>(output);
	pointers.input = static_cast<const char*>(input);
	pointers.scratch = scratch;

	if (pass.source == reduction_source::scratch)
	{
		launch_scan_kernel<
			Reducer,
			scratch_line<Reducer, accumulator_type>,
			accumulator_type
		>(stream, grid_size, pass, lines, axis_strides, pointers);
	}
	else
	{
		launch_scan_kernel<
			Reducer,
			operand_line<Reducer, accumulator_type, Out, In>,
			accumulator_type
		>(stream, grid_size, pass, lines, axis_strides, pointers);
	}
}

} // namespace cuda
} // namespace rexlib
