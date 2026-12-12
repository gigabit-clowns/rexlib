// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_pass.hpp"

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief One launch of a scan: what it scans, how a block shares the work
 * and whether each chunk starts from the chunks before it.
 *
 * A pass scans, for each of its lines, a run of elements: the elements of
 * the operands along the axis, or the accumulators an earlier pass left in
 * scratch, which it scans in place. The run is cut into chunks of
 * @ref chunk_size, and a work item is one chunk of the lines of one tile: a
 * block takes whole work items, so what each thread scans is fixed by the
 * pass and not by the size of the grid.
 *
 * A block is a tile of `REXLIB_CUDA_BLOCK_SIZE / rows` lines by @ref rows
 * threads each, adjacent threads being the rows of a line. One row scans
 * its chunk in order; a warp or a block scans it a tile of `rows` elements
 * at a time, each tile starting from the last element of the one before.
 *
 * Plain, so that a `.cpp` plans it and a `.cu` launches it.
 */
struct scan_pass
{
	/// Threads that scan the chunk of one line: 1, 32 or
	/// `REXLIB_CUDA_BLOCK_SIZE`.
	unsigned rows;

	/// Lines of the launch.
	std::uint64_t line_count;

	/// Elements, or accumulators, of each line.
	std::uint64_t length;

	/// Elements of a chunk. Every chunk but the last is whole.
	std::uint64_t chunk_size;

	/// Chunks of each line.
	std::uint64_t chunk_count;

	/// What is scanned: the operands, into the output, or the accumulators
	/// in scratch, in place.
	reduction_source source;

	/// Whether each chunk after the first of a line starts from the
	/// accumulator of every element before it, which scratch holds for the
	/// chunk before it, one slot per line and chunk.
	bool seeded;
};

} // namespace cuda
} // namespace rexlib
