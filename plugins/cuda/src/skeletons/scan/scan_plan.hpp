// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/flat_layout.hpp"
#include "../../loops/kernel_layout.hpp"
#include "../../loops/reduction_pass.hpp"
#include "../../loops/scan_pass.hpp"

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
 * @brief The launches of a scan of one input into one output along an
 * axis: the layout of its lines, split for the kernels, and the passes
 * that scan them.
 *
 * The lines are every position of the other axes, the output and then the
 * input, as core's @ref scan_layout_plan gives them when it scans line by
 * line, in bytes. The layout is split into the axes a kernel walks and the
 * axes the host walks, one launch per position (@ref kernel_layout).
 *
 * A line that one pass can share among its threads is scanned by one
 * scan pass. A longer one is cut into chunks, and for each launch of the
 * lines three passes run in order: a reduction pass leaves the accumulator
 * of each chunk in scratch, a scan pass scans those accumulators in place,
 * and a scan pass scans every chunk from the accumulator of the chunks
 * before it. The bound on the threads a split takes keeps the chunks of a
 * line few enough for the second pass to scan them as one chunk.
 *
 * How many threads scan a line, how long a chunk is and so how the
 * elements are merged follow from the extents and the strides alone, never
 * from the device, so a scan gives the same bits on every run. Each element
 * is the merge of exactly the elements up to it, each lifted once, with no
 * identity merged in.
 */
class scan_plan
{
public:
	/**
	 * @brief Plan the launches of a scan.
	 *
	 * @param layouts The iteration, planned line by line: every axis but the
	 * scan axis is a batch axis.
	 * @param output_element_size The size in bytes of the elements of the
	 * output.
	 * @param input_element_size The size in bytes of the elements of the
	 * input.
	 *
	 * @throws std::invalid_argument If the iteration has slab axes, or if
	 * the output and the input do not have the same extent along the axis.
	 */
	scan_plan(
		const scan_layout_plan &layouts,
		std::size_t output_element_size,
		std::size_t input_element_size
	);

	/**
	 * @brief Get the layout of the lines.
	 *
	 * @return const kernel_layout& The output and then the input, placed at
	 * the first element of each line.
	 */
	const kernel_layout& get_lines_layout() const noexcept;

	/**
	 * @brief Get the layout of a line, for the reduction of its chunks.
	 *
	 * @return flat_layout<1> The scan axis over the input, from where the
	 * lines layout places it: one axis, or none when the line is one
	 * element long.
	 */
	flat_layout<1> make_axis_layout() const noexcept;

	/**
	 * @brief Get the strides of the operands along the scan axis.
	 *
	 * @return const std::array<std::int64_t, 2>& The strides of the output
	 * and of the input, in bytes.
	 */
	const std::array<std::int64_t, 2>& get_axis_strides() const noexcept;

	/**
	 * @brief Tell whether a reduction of the chunks runs before the scan
	 * passes.
	 *
	 * @return true The lines are cut into chunks.
	 * @return false One scan pass scans every line whole.
	 */
	bool has_chunk_reduction() const noexcept;

	/**
	 * @brief Get the reduction of the chunks.
	 *
	 * @return const reduction_pass& The pass, whose sink is scratch: one
	 * accumulator per line and chunk. Only meaningful when
	 * @ref has_chunk_reduction.
	 */
	const reduction_pass& get_chunk_reduction() const noexcept;

	/**
	 * @brief Get the scan passes of each launch of the lines.
	 *
	 * @return span<const scan_pass> The passes, in order, after the
	 * reduction of the chunks when there is one. None when there is
	 * nothing to scan.
	 */
	span<const scan_pass> get_scans() const noexcept;

	/**
	 * @brief Get the accumulators the passes keep in scratch.
	 *
	 * @return std::uint64_t One per line and chunk, 0 when the lines are
	 * not cut into chunks.
	 */
	std::uint64_t get_scratch_slot_count() const noexcept;

private:
	kernel_layout m_lines_layout;
	std::uint64_t m_length;
	std::array<std::int64_t, 2> m_axis_strides;
	bool m_has_chunk_reduction;
	reduction_pass m_chunk_reduction;
	std::vector<scan_pass> m_scans;
	std::uint64_t m_scratch_slot_count;
};

/**
 * @brief Size the grid of a scan pass.
 *
 * A block per work item, until the grid would hold more blocks than
 * @ref REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR for each multiprocessor or than
 * the device takes; past that each block takes several work items.
 *
 * @param pass The pass.
 * @param profile The profile of the device.
 * @return unsigned The number of blocks. Zero when there are no lines.
 */
unsigned make_scan_grid_size(
	const scan_pass &pass,
	const device_profile &profile
) noexcept;

} // namespace cuda
} // namespace rexlib
