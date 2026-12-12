// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_pass.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief How the threads of a selection share its work.
 */
enum class top_selection_regime
{
	/// One thread selects a line whole, in a heap in the outputs: for
	/// short lines.
	thread,

	/// A block selects a partition of a line, in a run in shared memory.
	block,

	/// The elements of the lines are sorted together, and the first of
	/// each line are kept: for more elements kept than a run holds.
	sort
};

/**
 * @brief One launch of a selection by threads or by blocks: what it
 * selects from, how it is partitioned and where the elements kept go.
 *
 * A pass selects, for each of its lines, the elements that rank first
 * among a run of candidates: the elements of the source along the axis, or
 * the elements an earlier pass kept, in scratch. The candidates of a line
 * are cut into partitions of consecutive candidates, as even as can be,
 * each holding at least as many candidates as are kept. A work item is one
 * partition of one line, and the elements kept of it go to scratch, one
 * run per line and partition, or, for a pass of one partition, to the
 * outputs, each before the next.
 *
 * Plain, so that a `.cpp` plans it and a `.cu` launches it.
 */
struct top_selection_pass
{
	/// Who selects a partition: a thread or a block. Never
	/// top_selection_regime::sort.
	top_selection_regime regime;

	/// Lines of the launch.
	std::uint64_t line_count;

	/// Candidates of each line.
	std::uint64_t length;

	/// Elements kept of each partition: k.
	std::uint64_t kept;

	/// Partitions of each line.
	std::uint64_t partition_count;

	/// What is selected from: the source, or the runs of the previous pass
	/// in scratch.
	reduction_source source;

	/// Where the elements kept go: runs in scratch, or the outputs.
	reduction_sink sink;

	/// The pair of scratch arrays read when the source is scratch: 0 or 1.
	unsigned read_buffer;

	/// The pair of scratch arrays written when the sink is scratch: 0 or 1.
	unsigned write_buffer;
};

/**
 * @brief The launches of a selection by sorting, for a group of lines of
 * one launch of the lines.
 *
 * Every element of the lines of the group is staged as an entry in
 * scratch, the entries are sorted by line and then by rank, and the first
 * elements of each line are written to the outputs.
 *
 * Plain, so that a `.cpp` plans it and a `.cu` launches it.
 */
struct top_selection_sort_pass
{
	/// The first line of the group, within the launch.
	std::uint64_t first_line;

	/// Lines of the group.
	std::uint64_t line_count;

	/// Elements of each line.
	std::uint64_t length;

	/// Elements kept of each line: k.
	std::uint64_t kept;

	/// Bytes of the temporary storage of the sort, as its launcher sized
	/// it for the largest group.
	std::uint64_t sort_storage_bytes;

	/// Blocks of the launch that stages the entries.
	unsigned stage_grid_size;

	/// Blocks of the launch that writes the outputs.
	unsigned gather_grid_size;
};

/**
 * @brief The memory a selection reads and writes.
 *
 * Plain, so that a `.cpp` fills it and a `.cu` reads it.
 */
struct top_selection_memory
{
	/// The start of the buffer of the values.
	void *values;

	/// The start of the buffer of the indices.
	void *indices;

	/// The start of the buffer of the source.
	const void *source;

	/// The values kept of the runs of each pair of scratch arrays, in the
	/// storage type of the source. Null where the selection has none.
	std::array<void*, 2> run_values;

	/// The positions kept of the runs of each pair of scratch arrays.
	std::array<std::int64_t*, 2> run_positions;

	/// The entries of a selection by sorting. Null for any other.
	void *sort_entries;

	/// The temporary storage of the sort. Null for any other selection.
	void *sort_storage;
};

/**
 * @brief The size of an entry of a selection by sorting: the line and the
 * position of an element, as 64 bit integers, then its value.
 *
 * @param value_size The size in bytes of the value.
 * @return std::size_t The size in bytes of the entry, with the value padded
 * to a multiple of 8 bytes.
 */
constexpr std::size_t make_top_selection_sort_entry_size(
	std::size_t value_size
) noexcept
{
	return 2 * sizeof(std::int64_t) +
		(value_size + sizeof(std::int64_t) - 1) /
			sizeof(std::int64_t) * sizeof(std::int64_t);
}

} // namespace cuda
} // namespace rexlib
