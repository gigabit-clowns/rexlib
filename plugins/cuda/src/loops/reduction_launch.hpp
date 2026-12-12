// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "elementwise_launch.hpp"
#include "flat_layout.hpp"
#include "reduction_pass.hpp"

#include "../config.hpp"
#include "../hardware/error.hpp"
#include "../numerical/load_store.hpp"

#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>

#include <cub/block/block_reduce.cuh>
#include <cub/warp/warp_reduce.cuh>

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The accumulator of a reducer over operands of given storage types.
 *
 * @tparam Reducer The reducer.
 * @tparam Out The storage type of the output.
 * @tparam In The storage type of the first input.
 */
template <typename Reducer, typename Out, typename In>
using reduction_accumulator_t =
	typename Reducer::template accumulator_type<
		compute_type_t<Out>,
		compute_type_t<In>
	>;

/**
 * @brief Whether a reducer has the accumulator of no elements.
 */
template <typename Reducer, typename Accumulator, typename = void>
struct has_reducer_identity : std::false_type {};

template <typename Reducer, typename Accumulator>
struct has_reducer_identity<
	Reducer,
	Accumulator,
	decltype(
		static_cast<void>(
			std::declval<const Reducer&>().template identity<Accumulator>()
		)
	)
> : std::true_type {};

/**
 * @brief Merges two accumulators with a reducer, for CUB.
 */
template <typename Reducer>
struct reducer_merge
{
	Reducer reducer;

	template <typename Accumulator>
	__device__ Accumulator operator()(
		const Accumulator &accumulator,
		const Accumulator &other
	) const noexcept
	{
		return reducer.merge(accumulator, other);
	}
};

/**
 * @brief Get the offset of an element of every operand of a layout.
 *
 * @tparam Operands Number of operands.
 * @param layout The layout.
 * @param index The linear index of the element, innermost axis first.
 * @return std::array<std::int64_t, Operands> The offset of each operand,
 * in bytes.
 */
template <std::size_t Operands>
__device__ inline std::array<std::int64_t, Operands> locate(
	const flat_layout<Operands> &layout,
	std::uint64_t index
) noexcept
{
	std::array<std::int64_t, Operands> offsets;
	for (std::size_t operand = 0; operand < Operands; ++operand)
	{
		offsets[operand] = layout.get_offset(operand);
	}
	for (std::size_t axis = 0; axis < layout.get_rank(); ++axis)
	{
		const auto extent = layout.get_extent(axis);
		const auto position = static_cast<std::int64_t>(index % extent);
		index /= extent;
		for (std::size_t operand = 0; operand < Operands; ++operand)
		{
			offsets[operand] += position * layout.get_stride(operand, axis);
		}
	}
	return offsets;
}

/**
 * @brief The memory a pass of a reduction reads and writes.
 *
 * @tparam Out The storage type of the output.
 * @tparam Inputs Number of inputs.
 */
template <typename Out, std::size_t Inputs>
struct reduction_pointers
{
	/// The start of the buffer of the output.
	char *output;

	/// The start of the buffer of each input.
	std::array<const char*, Inputs> inputs;

	/// One accumulator per kept element and chunk, which the first pass of
	/// two writes and the second reads.
	void *scratch;
};

/**
 * @brief Lift the element of every input at an offset into an accumulator.
 *
 * The offsets of the reduced layout hold those of the inputs and then those
 * of its counters, which are the indices of the element: a counter's
 * elements are one byte apart.
 *
 * @return Accumulator What the reducer lifts the loaded values and the
 * indices into.
 */
template <
	typename Accumulator,
	typename Reducer,
	typename... Ins,
	std::size_t Inputs,
	std::size_t Reduced,
	std::size_t... InputIndices,
	std::size_t... CounterIndices
>
__device__ inline Accumulator lift_inputs(
	const Reducer &reducer,
	const std::array<const char*, Inputs> &inputs,
	const std::array<std::int64_t, Inputs + 1> &kept_offsets,
	const std::array<std::int64_t, Reduced> &reduced_offsets,
	std::index_sequence<InputIndices...> /*input_indices*/,
	std::index_sequence<CounterIndices...> /*counter_indices*/
) noexcept
{
	return reducer.template lift<Accumulator>(
		load(
			reinterpret_cast<const Ins*>(
				inputs[InputIndices] + kept_offsets[InputIndices] +
				reduced_offsets[InputIndices]
			)
		)...,
		reduced_offsets[Inputs + CounterIndices]...
	);
}

/**
 * @brief Fold the element of every input at an offset into an accumulator.
 *
 * The indices of the element come after the values, as in
 * @ref lift_inputs.
 *
 * @return Accumulator The accumulator of the elements before and this one,
 * through the reducer's `accumulate` where it has one, or the merge of
 * what it lifts the loaded values and the indices into.
 */
template <
	typename Accumulator,
	typename Reducer,
	typename... Ins,
	std::size_t Inputs,
	std::size_t Reduced,
	std::size_t... InputIndices,
	std::size_t... CounterIndices
>
__device__ inline Accumulator accumulate_inputs(
	const Reducer &reducer,
	const Accumulator &accumulator,
	const std::array<const char*, Inputs> &inputs,
	const std::array<std::int64_t, Inputs + 1> &kept_offsets,
	const std::array<std::int64_t, Reduced> &reduced_offsets,
	std::index_sequence<InputIndices...> /*input_indices*/,
	std::index_sequence<CounterIndices...> /*counter_indices*/
) noexcept
{
	return portable::accumulate(
		reducer,
		accumulator,
		load(
			reinterpret_cast<const Ins*>(
				inputs[InputIndices] + kept_offsets[InputIndices] +
				reduced_offsets[InputIndices]
			)
		)...,
		reduced_offsets[Inputs + CounterIndices]...
	);
}

/**
 * @brief Merge what the rows of each lane of a block folded, into the
 * first row of the lane.
 *
 * One row per lane merges nothing.
 *
 * @tparam Reducer The reducer.
 * @tparam Accumulator Its accumulator.
 * @tparam Rows Threads of each lane.
 */
template <typename Reducer, typename Accumulator, unsigned Rows>
struct row_merge
{
	__device__ static Accumulator merge(
		const Reducer& /*reducer*/,
		const Accumulator &accumulator,
		unsigned /*lane*/,
		int /*valid_rows*/
	) noexcept
	{
		return accumulator;
	}
};

/// The rows of a lane are a warp, merged with CUB's warp reduction.
template <typename Reducer, typename Accumulator>
struct row_merge<Reducer, Accumulator, 32>
{
	__device__ static Accumulator merge(
		const Reducer &reducer,
		const Accumulator &accumulator,
		unsigned lane,
		int valid_rows
	) noexcept
	{
		using warp_reduce = cub::WarpReduce<Accumulator>;
		__shared__ typename warp_reduce::TempStorage
			storage[REXLIB_CUDA_BLOCK_SIZE / 32];

		const auto result = warp_reduce(storage[lane]).Reduce(
			accumulator,
			reducer_merge<Reducer>{ reducer },
			valid_rows
		);
		__syncwarp();
		return result;
	}
};

/// The rows of a lane are the block, merged with CUB's block reduction by
/// warps, which needs no commutativity.
template <typename Reducer, typename Accumulator>
struct row_merge<Reducer, Accumulator, REXLIB_CUDA_BLOCK_SIZE>
{
	__device__ static Accumulator merge(
		const Reducer &reducer,
		const Accumulator &accumulator,
		unsigned /*lane*/,
		int valid_rows
	) noexcept
	{
		using block_reduce = cub::BlockReduce<
			Accumulator,
			REXLIB_CUDA_BLOCK_SIZE,
			cub::BLOCK_REDUCE_WARP_REDUCTIONS
		>;
		__shared__ typename block_reduce::TempStorage storage;

		const auto result = block_reduce(storage).Reduce(
			accumulator,
			reducer_merge<Reducer>{ reducer },
			valid_rows
		);
		__syncthreads();
		return result;
	}
};

/**
 * @brief A tile whose threads go through the rows of a lane first: the
 * rows of a lane are adjacent threads, a warp or the block, and merge with
 * CUB (@ref row_merge).
 *
 * It suits a reduced axis closer in memory than the kept one, which the
 * adjacent threads then read adjacent elements of.
 *
 * @tparam Rows Threads of each lane: 1, 32 or the block.
 */
template <unsigned Rows>
struct rows_first_tile
{
	static_assert(
		REXLIB_CUDA_BLOCK_SIZE % Rows == 0,
		"The rows must divide the block."
	);

	__device__ explicit rows_first_tile(const reduction_pass& /*pass*/)
		noexcept
	{
	}

	__device__ unsigned get_rows() const noexcept
	{
		return Rows;
	}

	__device__ unsigned get_lanes() const noexcept
	{
		return REXLIB_CUDA_BLOCK_SIZE / Rows;
	}

	__device__ unsigned get_lane() const noexcept
	{
		return threadIdx.x / Rows;
	}

	__device__ unsigned get_row() const noexcept
	{
		return threadIdx.x % Rows;
	}

	template <typename Reducer, typename Accumulator>
	__device__ Accumulator merge(
		const Reducer &reducer,
		const Accumulator &accumulator,
		int valid_rows
	) const noexcept
	{
		return row_merge<Reducer, Accumulator, Rows>::merge(
			reducer,
			accumulator,
			get_lane(),
			valid_rows
		);
	}
};

/**
 * @brief A tile whose threads go through the lanes first: adjacent threads
 * hold adjacent kept elements of the same row, and the rows of each lane
 * merge through shared memory, in a tree of fixed shape.
 *
 * It suits a kept axis closer in memory than the reduced one, which the
 * adjacent threads then read adjacent elements of. The pass gives the rows,
 * a power of two that divides the block.
 */
struct lanes_first_tile
{
	unsigned rows;
	unsigned lanes;

	__device__ explicit lanes_first_tile(const reduction_pass &pass)
		noexcept
		: rows(pass.rows)
		, lanes(REXLIB_CUDA_BLOCK_SIZE / pass.rows)
	{
	}

	__device__ unsigned get_rows() const noexcept
	{
		return rows;
	}

	__device__ unsigned get_lanes() const noexcept
	{
		return lanes;
	}

	__device__ unsigned get_lane() const noexcept
	{
		return threadIdx.x % lanes;
	}

	__device__ unsigned get_row() const noexcept
	{
		return threadIdx.x / lanes;
	}

	/// Each step merges the upper half of the rows still holding values
	/// into the lower half, so the first row ends with every row's, merged
	/// in the same order on every run. Every thread of the block takes part.
	template <typename Reducer, typename Accumulator>
	__device__ Accumulator merge(
		const Reducer &reducer,
		const Accumulator &accumulator,
		int valid_rows
	) const noexcept
	{
		__shared__ alignas(Accumulator) unsigned char
			storage[REXLIB_CUDA_BLOCK_SIZE * sizeof(Accumulator)];
		auto *const slots = reinterpret_cast<Accumulator*>(storage);

		const auto row = get_row();
		auto result = accumulator;
		slots[threadIdx.x] = result;
		__syncthreads();
		for (unsigned half = rows / 2; half > 0; half /= 2)
		{
			if (static_cast<int>(row + half) < valid_rows && row < half)
			{
				result = reducer.merge(
					result,
					slots[threadIdx.x + half * lanes]
				);
				slots[threadIdx.x] = result;
			}
			__syncthreads();
		}
		return result;
	}
};

/**
 * @brief Fold the work items of a pass of a reduction.
 *
 * Each block takes whole work items, a grid-stride loop over them. The
 * rows of a lane fold every `rows`-th element of its chunk from their own,
 * each starting from the first element it takes, and then merge what they
 * folded as the tile does. The first row of the lane writes the result: an
 * accumulator to scratch, or the finalized output element.
 *
 * A row locates its first element once per work item, and then steps along
 * the innermost reduced axis, locating anew only where it wraps. The
 * counters step with the inputs, so the index of an element travels in its
 * accumulator through every merge, of a tile and of scratch alike.
 *
 * @tparam Reducer The reducer.
 * @tparam Tile How the threads of a block share a tile:
 * @ref rows_first_tile or @ref lanes_first_tile.
 * @tparam Counters Number of counters of the reduced layout.
 * @tparam Out The storage type of the output.
 * @tparam Ins The storage type of each input.
 * @param reducer The reducer.
 * @param pass The pass.
 * @param kept The layout of the kept axes: the inputs, then the output.
 * @param reduced The layout of the reduced axes: the inputs, then the
 * counters.
 * @param pointers The memory of the pass.
 */
template <
	typename Reducer,
	typename Tile,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE) reduction_kernel(
	Reducer reducer,
	reduction_pass pass,
	flat_layout<sizeof...(Ins) + 1> kept,
	flat_layout<sizeof...(Ins) + Counters> reduced,
	reduction_pointers<Out, sizeof...(Ins)> pointers
)
{
	using first_input_type = typename std::tuple_element<
		0,
		std::tuple<Ins...>
	>::type;
	using accumulator_type =
		reduction_accumulator_t<Reducer, Out, first_input_type>;
	constexpr std::size_t input_count = sizeof...(Ins);
	constexpr std::size_t reduced_operand_count = input_count + Counters;
	const Tile shape(pass);
	const std::uint64_t rows = shape.get_rows();
	const std::uint64_t lanes = shape.get_lanes();
	const unsigned lane = shape.get_lane();
	const unsigned row = shape.get_row();

	// A step of a row along the innermost reduced axis.
	const bool has_reduced_axis = reduced.get_rank() != 0;
	const std::uint64_t innermost_extent =
		has_reduced_axis ? reduced.get_extent(0) : 1;
	std::array<std::int64_t, reduced_operand_count> row_steps = {};
	for (std::size_t operand = 0; operand < reduced_operand_count; ++operand)
	{
		row_steps[operand] = has_reduced_axis
			? static_cast<std::int64_t>(rows) * reduced.get_stride(operand, 0)
			: 0;
	}

	const auto tile_count = (pass.kept_count + lanes - 1) / lanes;
	const auto item_count = tile_count * pass.chunk_count;
	auto *const scratch = static_cast<accumulator_type*>(pointers.scratch);

	for (auto item = std::uint64_t(blockIdx.x); item < item_count;
		item += gridDim.x)
	{
		const auto tile = item / pass.chunk_count;
		const auto chunk = item % pass.chunk_count;
		const auto kept_index = tile * lanes + lane;
		const bool is_kept = kept_index < pass.kept_count;
		const auto begin = chunk * pass.chunk_size;
		const auto end = begin + pass.chunk_size < pass.reduced_count
			? begin + pass.chunk_size
			: pass.reduced_count;
		const auto length = end > begin ? end - begin : 0;

		const auto kept_offsets = locate(kept, is_kept ? kept_index : 0);

		accumulator_type accumulator = accumulator_type();
		if (is_kept && pass.source == reduction_source::operands)
		{
			auto index = begin + row;
			auto reduced_offsets = locate(reduced, index < end ? index : 0);
			auto position = index % innermost_extent;
			bool is_seeded = false;
			for (; index < end; index += rows)
			{
				accumulator = is_seeded
					? accumulate_inputs<accumulator_type, Reducer, Ins...>(
						reducer,
						accumulator,
						pointers.inputs,
						kept_offsets,
						reduced_offsets,
						std::index_sequence_for<Ins...>(),
						std::make_index_sequence<Counters>()
					)
					: lift_inputs<accumulator_type, Reducer, Ins...>(
						reducer,
						pointers.inputs,
						kept_offsets,
						reduced_offsets,
						std::index_sequence_for<Ins...>(),
						std::make_index_sequence<Counters>()
					);
				is_seeded = true;

				position += rows;
				if (position < innermost_extent)
				{
					for (std::size_t operand = 0; operand < reduced_operand_count;
						++operand)
					{
						reduced_offsets[operand] += row_steps[operand];
					}
				}
				else if (index + rows < end)
				{
					reduced_offsets = locate(reduced, index + rows);
					position = (index + rows) % innermost_extent;
				}
			}
		}
		else if (is_kept)
		{
			bool is_seeded = false;
			for (auto index = begin + row; index < end; index += rows)
			{
				const auto value =
					scratch[kept_index * pass.reduced_count + index];
				accumulator = is_seeded
					? reducer.merge(accumulator, value)
					: value;
				is_seeded = true;
			}
		}

		if (length == 0)
		{
			if constexpr (
				has_reducer_identity<Reducer, accumulator_type>::value
			)
			{
				accumulator = reducer.template identity<accumulator_type>();
			}
			else
			{
				__trap();
			}
		}
		else
		{
			// Every row holds an element when the chunk is that long.
			const auto valid_rows =
				static_cast<int>(length < rows ? length : rows);
			accumulator = shape.merge(reducer, accumulator, valid_rows);
		}

		if (row != 0 || !is_kept)
		{
			continue;
		}
		if (pass.sink == reduction_sink::scratch)
		{
			auto &slot = scratch[kept_index * pass.chunk_count + chunk];
			slot = pass.accumulate
				? reducer.merge(slot, accumulator)
				: accumulator;
		}
		else
		{
			store(
				reinterpret_cast<Out*>(
					pointers.output + kept_offsets[input_count]
				),
				reducer.finalize(accumulator, pass.fold_count)
			);
		}
	}
}

/**
 * @brief Launch a pass of a reduction.
 *
 * @tparam Reducer The reducer, default constructible.
 * @tparam Counters Number of counters of the reduced layout, each of which
 * hands the reducer an index after the elements.
 * @tparam Out The storage type of the output.
 * @tparam Ins The storage type of each input.
 * @param stream The stream the work is issued on.
 * @param grid_size Blocks of the grid. Nothing is launched for none.
 * @param pass The pass.
 * @param kept The layout of the kept axes: the inputs, then the output.
 * @param reduced The layout of the reduced axes: the inputs, then the
 * counters.
 * @param pointers The memory of the pass.
 *
 * @throws error If the launch fails.
 */
template <
	typename Reducer,
	std::size_t Counters,
	typename Out,
	typename... Ins
>
void launch_reduction(
	cudaStream_t stream,
	unsigned grid_size,
	const reduction_pass &pass,
	const flat_layout<sizeof...(Ins) + 1> &kept,
	const flat_layout<sizeof...(Ins) + Counters> &reduced,
	const reduction_pointers<Out, sizeof...(Ins)> &pointers
)
{
	static_assert(
		sizeof(Reducer) + sizeof(reduction_pass) + sizeof(kept) +
			sizeof(reduced) + sizeof(pointers) <= max_kernel_parameter_size,
		"The parameters of the kernel are larger than a kernel can take."
	);

	if (grid_size == 0)
	{
		return;
	}

	const Reducer reducer = Reducer();
	if (pass.rows == 1)
	{
		reduction_kernel<Reducer, rows_first_tile<1>, Counters, Out, Ins...>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, kept, reduced, pointers
			);
	}
	else if (pass.order == reduction_order::lanes_first)
	{
		reduction_kernel<Reducer, lanes_first_tile, Counters, Out, Ins...>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, kept, reduced, pointers
			);
	}
	else if (pass.rows == 32)
	{
		reduction_kernel<Reducer, rows_first_tile<32>, Counters, Out, Ins...>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, kept, reduced, pointers
			);
	}
	else
	{
		using block_tile = rows_first_tile<REXLIB_CUDA_BLOCK_SIZE>;
		reduction_kernel<Reducer, block_tile, Counters, Out, Ins...>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, kept, reduced, pointers
			);
	}
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace cuda
} // namespace rexlib
