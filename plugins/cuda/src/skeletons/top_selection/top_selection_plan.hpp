// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/kernel_layout.hpp"
#include "../../loops/top_selection_pass.hpp"

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{

class scan_layout_plan;

namespace cuda
{

class device_profile;

/**
 * @brief The launches of a selection along an axis of the elements an order
 * puts first: the layout of its lines, split for the kernels, how its
 * threads share the work and the passes that select.
 *
 * The lines are every position of the other axes, the values, the indices
 * and then the source, as core's @ref scan_layout_plan gives them when it
 * plans line by line, in bytes. The layout is split into the axes a kernel
 * walks and the axes the host walks, one launch per position
 * (@ref kernel_layout).
 *
 * Of each line of n elements, k are kept. The regime follows from n and k:
 *
 * - n at most `REXLIB_CUDA_TOP_SELECTION_WARP_LENGTH`: one warp selects a
 *   line, in one pass;
 * - otherwise k at most `REXLIB_CUDA_TOP_SELECTION_MAX_KEPT`: blocks
 *   select, a partition of a line each. Where a line is cut into several
 *   partitions, each leaves the elements it keeps in scratch, and further
 *   passes select among them, until one partition of each line is left,
 *   which writes the outputs;
 * - otherwise every element of a group of lines is sorted, and the first k
 *   of each line are kept.
 *
 * The elements of a line rank in a strict total order (see
 * portable::ranks_before), so the elements kept do not depend on the
 * regime, the partitions or the threads. So the plan may depend on the
 * device: it cuts lines into no more partitions than its budget, which
 * @ref make_top_selection_partition_budget makes one wave of the device.
 */
class top_selection_plan
{
public:
	/**
	 * @brief Plan the launches of a selection.
	 *
	 * @param layouts The iteration, planned line by line: every axis but the
	 * axis selected along is a batch axis.
	 * @param value_size The size in bytes of the elements of the source and
	 * of the values.
	 * @param partition_budget The partitions a pass cuts its lines into at
	 * most, all lines together; at least 1.
	 *
	 * @throws std::invalid_argument If the iteration has slab axes, if the
	 * values and the indices do not have the same extent along the axis or
	 * if they have more elements along it than the source.
	 */
	top_selection_plan(
		const scan_layout_plan &layouts,
		std::size_t value_size,
		std::uint64_t partition_budget
	);

	/**
	 * @brief Get the layout of the lines.
	 *
	 * @return const kernel_layout& The values, the indices and the source,
	 * placed at the first element of each line.
	 */
	const kernel_layout& get_lines_layout() const noexcept;

	/**
	 * @brief Get the strides of the operands along the axis.
	 *
	 * @return const std::array<std::int64_t, 3>& The strides of the values,
	 * of the indices and of the source, in bytes.
	 */
	const std::array<std::int64_t, 3>& get_axis_strides() const noexcept;

	/**
	 * @brief Get how the threads share the work.
	 *
	 * @return top_selection_regime The regime.
	 */
	top_selection_regime get_regime() const noexcept;

	/**
	 * @brief Get the passes of each launch of the lines, for a selection by
	 * threads or by blocks.
	 *
	 * @return span<const top_selection_pass> The passes, in order. None when
	 * nothing is kept, there are no lines, or the selection sorts.
	 */
	span<const top_selection_pass> get_passes() const noexcept;

	/**
	 * @brief Get the elements the runs of a pair of scratch arrays hold.
	 *
	 * @param buffer The pair: 0 or 1.
	 * @return std::uint64_t The slots of the largest pass that writes the
	 * pair, 0 when none does.
	 */
	std::uint64_t get_run_slot_count(unsigned buffer) const noexcept;

	/**
	 * @brief Get the lines a selection by sorting sorts together.
	 *
	 * @return std::uint64_t The lines of a group, at most those of a launch.
	 * 0 unless the selection sorts.
	 */
	std::uint64_t get_sort_group_line_count() const noexcept;

	/**
	 * @brief Get the entries a selection by sorting stages.
	 *
	 * @return std::uint64_t The entries of a whole group. 0 unless the
	 * selection sorts.
	 */
	std::uint64_t get_sort_entry_count() const noexcept;

	/**
	 * @brief Get the size of the elements of the source and of the values.
	 *
	 * @return std::size_t The size in bytes.
	 */
	std::size_t get_value_size() const noexcept;

	/**
	 * @brief Get the elements of each line.
	 *
	 * @return std::uint64_t n, the extent of the source along the axis.
	 */
	std::uint64_t get_length() const noexcept;

	/**
	 * @brief Get the elements kept of each line.
	 *
	 * @return std::uint64_t k, the extent of the values along the axis.
	 */
	std::uint64_t get_kept() const noexcept;

private:
	kernel_layout m_lines_layout;
	std::array<std::int64_t, 3> m_axis_strides;
	std::size_t m_value_size;
	std::uint64_t m_partition_budget;
	std::uint64_t m_length;
	std::uint64_t m_kept;
	top_selection_regime m_regime;
	std::vector<top_selection_pass> m_passes;
	std::array<std::uint64_t, 2> m_run_slot_counts;
	std::uint64_t m_sort_group_line_count;

	void plan_block_passes();
	void plan_sort_groups(std::size_t value_size);
};

/**
 * @brief Make the partitions a pass of a selection on a device cuts its
 * lines into at most: one wave of its block kernel.
 *
 * @param profile The profile of the device.
 * @return std::uint64_t The multiprocessors times
 * @ref REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR. Never zero.
 */
std::uint64_t make_top_selection_partition_budget(
	const device_profile &profile
) noexcept;

/**
 * @brief Size the grid of a launch of a selection.
 *
 * A block per group of work items, until the grid would hold more blocks
 * than @ref REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR for each multiprocessor or
 * than the device takes; past that each block takes several groups.
 *
 * @param work_items The work items of the launch.
 * @param items_per_block The work items of a block in one step: 1 for a
 * block per partition, the block size for a thread per item.
 * @param profile The profile of the device.
 * @return unsigned The number of blocks. Zero when there are no work items.
 */
unsigned make_top_selection_grid_size(
	std::uint64_t work_items,
	std::uint64_t items_per_block,
	const device_profile &profile
) noexcept;

} // namespace cuda
} // namespace rexlib
