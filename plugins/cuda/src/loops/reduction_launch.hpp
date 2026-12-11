// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "elementwise_launch.hpp"
#include "flat_layout.hpp"
#include "reduction_pass.hpp"

#include "../config.hpp"
#include "../hardware/error.hpp"
#include "../numerical/load_store.hpp"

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
 * @return Accumulator What the reducer lifts the loaded values into.
 */
template <
	typename Accumulator,
	typename Reducer,
	typename... Ins,
	std::size_t Inputs,
	std::size_t... InputIndices
>
__device__ inline Accumulator lift_inputs(
	const Reducer &reducer,
	const std::array<const char*, Inputs> &inputs,
	const std::array<std::int64_t, Inputs + 1> &kept_offsets,
	const std::array<std::int64_t, Inputs> &reduced_offsets,
	std::index_sequence<InputIndices...> /*input_indices*/
) noexcept
{
	return reducer.template lift<Accumulator>(
		load(
			reinterpret_cast<const Ins*>(
				inputs[InputIndices] + kept_offsets[InputIndices] +
				reduced_offsets[InputIndices]
			)
		)...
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
 * @brief Fold the work items of a pass of a reduction.
 *
 * Each block takes whole work items, a grid-stride loop over them. The
 * rows of a lane fold every `Rows`-th element of its chunk from their own,
 * each starting from the first element it takes, and then merge what they
 * folded (@ref row_merge). The first row of the lane writes the result: an
 * accumulator to scratch, or the finalized output element.
 *
 * @tparam Reducer The reducer.
 * @tparam Rows Threads that fold the chunk of one kept element.
 * @tparam Out The storage type of the output.
 * @tparam Ins The storage type of each input.
 * @param reducer The reducer.
 * @param pass The pass.
 * @param kept The layout of the kept axes: the inputs, then the output.
 * @param reduced The layout of the reduced axes: the inputs.
 * @param pointers The memory of the pass.
 */
template <typename Reducer, unsigned Rows, typename Out, typename... Ins>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE) reduction_kernel(
	Reducer reducer,
	reduction_pass pass,
	flat_layout<sizeof...(Ins) + 1> kept,
	flat_layout<sizeof...(Ins)> reduced,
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
	constexpr unsigned lanes = REXLIB_CUDA_BLOCK_SIZE / Rows;
	static_assert(
		Rows * lanes == REXLIB_CUDA_BLOCK_SIZE,
		"The rows must divide the block."
	);

	const unsigned lane = threadIdx.x / Rows;
	const unsigned row = threadIdx.x % Rows;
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
		if (is_kept)
		{
			bool is_seeded = false;
			for (auto index = begin + row; index < end; index += Rows)
			{
				accumulator_type value;
				if (pass.source == reduction_source::operands)
				{
					value = lift_inputs<accumulator_type, Reducer, Ins...>(
						reducer,
						pointers.inputs,
						kept_offsets,
						locate(reduced, index),
						std::index_sequence_for<Ins...>()
					);
				}
				else
				{
					value = scratch[kept_index * pass.reduced_count + index];
				}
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
				static_cast<int>(length < Rows ? length : Rows);
			accumulator = row_merge<Reducer, accumulator_type, Rows>::merge(
				reducer,
				accumulator,
				lane,
				valid_rows
			);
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
 * @tparam Out The storage type of the output.
 * @tparam Ins The storage type of each input.
 * @param stream The stream the work is issued on.
 * @param grid_size Blocks of the grid. Nothing is launched for none.
 * @param pass The pass.
 * @param kept The layout of the kept axes: the inputs, then the output.
 * @param reduced The layout of the reduced axes: the inputs.
 * @param pointers The memory of the pass.
 *
 * @throws error If the launch fails.
 */
template <typename Reducer, typename Out, typename... Ins>
void launch_reduction(
	cudaStream_t stream,
	unsigned grid_size,
	const reduction_pass &pass,
	const flat_layout<sizeof...(Ins) + 1> &kept,
	const flat_layout<sizeof...(Ins)> &reduced,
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
	switch (pass.rows)
	{
	case 1:
		reduction_kernel<Reducer, 1, Out, Ins...>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, kept, reduced, pointers
			);
		break;
	case 32:
		reduction_kernel<Reducer, 32, Out, Ins...>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, kept, reduced, pointers
			);
		break;
	default:
		reduction_kernel<Reducer, REXLIB_CUDA_BLOCK_SIZE, Out, Ins...>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				reducer, pass, kept, reduced, pointers
			);
		break;
	}
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace cuda
} // namespace rexlib
