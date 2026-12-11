// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/// Where the elements a pass of a reduction folds come from.
enum class reduction_source
{
	/// The elements of the inputs, each lifted into an accumulator.
	operands,

	/// The accumulators an earlier pass left in scratch.
	scratch
};

/// Where a pass of a reduction leaves what it folded.
enum class reduction_sink
{
	/// One accumulator per output element and chunk, in scratch.
	scratch,

	/// The output elements, finalized.
	outputs
};

/// How the threads of a block go through its tile.
enum class reduction_order
{
	/// The rows of a lane are adjacent threads: for a reduced axis closer
	/// in memory than the kept one.
	rows_first,

	/// The lanes of a row are adjacent threads: for a kept axis closer in
	/// memory than the reduced one.
	lanes_first
};

/**
 * @brief One launch of a reduction: what it folds, how a block shares the
 * work and where the result goes.
 *
 * A pass folds, for each of its kept elements, a run of reduced elements:
 * the elements of the inputs along the reduced axes, or the accumulators an
 * earlier pass left. The run is cut into chunks of @ref chunk_size, and a
 * work item is one chunk of the kept elements of one tile: a block takes
 * whole work items, so what each thread folds is fixed by the pass and not
 * by the size of the grid.
 *
 * A block is a tile of `REXLIB_CUDA_BLOCK_SIZE / rows` kept elements, its
 * lanes, by @ref rows threads each. The threads of a lane fold every
 * @ref rows-th element of the chunk from their own, and then merge what
 * they folded in a fixed order. The @ref order says whether adjacent
 * threads are the rows of a lane or the lanes of a row.
 *
 * Plain, so that a `.cpp` plans it and a `.cu` launches it.
 */
struct reduction_pass
{
	/// Threads that fold the chunk of one kept element: a power of two
	/// that divides `REXLIB_CUDA_BLOCK_SIZE`, and 1, 32 or the block when
	/// the rows go first.
	unsigned rows;

	/// How the threads go through the tile.
	reduction_order order;

	/// Kept elements of the launch.
	std::uint64_t kept_count;

	/// Elements, or accumulators, folded into each kept element.
	std::uint64_t reduced_count;

	/// Elements of a chunk. Every chunk but the last is whole.
	std::uint64_t chunk_size;

	/// Chunks of each kept element: at least one, even with nothing to
	/// fold.
	std::uint64_t chunk_count;

	/// What is folded.
	reduction_source source;

	/// Where it goes.
	reduction_sink sink;

	/// Whether the accumulators of the sink are merged into instead of
	/// written, when the sink is scratch.
	bool accumulate;

	/// Elements of the inputs folded into each output element over every
	/// pass, the count a reducer finalizes with.
	std::uint64_t fold_count;
};

} // namespace cuda
} // namespace rexlib
