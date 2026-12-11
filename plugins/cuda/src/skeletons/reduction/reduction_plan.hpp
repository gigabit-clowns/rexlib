// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/kernel_layout.hpp"
#include "../../loops/reduction_pass.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{

class reduction_layout_plan;

namespace cuda
{

class device_profile;

/**
 * @brief The launches of a reduction: its layouts, split for the kernels,
 * and the passes that fold its elements.
 *
 * The kept layout holds the inputs and then the output, and the reduced
 * layout the inputs and then the counters, as core's
 * @ref reduction_layout_plan gives them, in bytes. A counter's elements are
 * one byte apart, so that its offset is the index of the element. Each is
 * split into the axes a kernel walks and the axes the host walks, one
 * launch per position (@ref kernel_layout).
 *
 * For each launch of the kept layout the passes run in order. The first
 * folds the elements of the inputs, once for each launch of the reduced
 * layout, each after the first merging into the accumulators of the one
 * before. Its run is cut into chunks when a split gives more threads work,
 * and it then leaves one accumulator per kept element and chunk in scratch,
 * which a second pass folds into the outputs. The bound on the threads a
 * split takes keeps the chunks few enough for one pass to fold.
 *
 * How many threads fold a run, how long a chunk is and so how the elements
 * are grouped follow from the extents alone, never from the device, so a
 * reduction gives the same bits on every run.
 */
class reduction_plan
{
public:
	/**
	 * @brief Plan the launches of a reduction.
	 *
	 * @param layouts The kept and the reduced layouts.
	 * @param input_element_sizes The size in bytes of the elements of each
	 * input.
	 * @param output_element_size The size in bytes of the elements of the
	 * output.
	 * @param counter_count The number of counters of the reduced layout,
	 * after the inputs.
	 *
	 * @throws std::invalid_argument If the layouts do not have an operand
	 * for each input and, in the kept one, the output, and in the reduced
	 * one, each counter.
	 */
	reduction_plan(
		const reduction_layout_plan &layouts,
		span<const std::size_t> input_element_sizes,
		std::size_t output_element_size,
		std::size_t counter_count
	);

	/**
	 * @brief Get the layout of the kept axes.
	 *
	 * @return const kernel_layout& The inputs and then the output.
	 */
	const kernel_layout& get_kept_layout() const noexcept;

	/**
	 * @brief Get the layout of the reduced axes.
	 *
	 * @return const kernel_layout& The inputs, as displacements from where
	 * the kept layout places them, and then the counters.
	 */
	const kernel_layout& get_reduced_layout() const noexcept;

	/**
	 * @brief Get the passes of each launch of the kept layout.
	 *
	 * @return span<const reduction_pass> The passes, in order. The first
	 * folds the inputs, once for each launch of the reduced layout, and
	 * then merges into its own accumulators when there is more than one.
	 */
	span<const reduction_pass> get_passes() const noexcept;

	/**
	 * @brief Get the accumulators the first pass leaves in scratch.
	 *
	 * @return std::uint64_t One per kept element and chunk, 0 when it
	 * writes the outputs.
	 */
	std::uint64_t get_scratch_slot_count() const noexcept;

private:
	kernel_layout m_kept_layout;
	kernel_layout m_reduced_layout;
	std::vector<reduction_pass> m_passes;
	std::uint64_t m_scratch_slot_count;
};

/**
 * @brief Plan how the threads of a pass share a run of a reduction.
 *
 * A run long enough to share goes to a warp for each kept element, or to a
 * whole block when the kept elements are too few to fill a device. When
 * the lanes go first, a tile holds instead as many lanes as the kept
 * elements, rounded up to a power of two, and the rows that fill the block.
 * A run is cut into chunks of @ref REXLIB_CUDA_REDUCTION_CHUNK elements per
 * thread, longer ones when that would need more than
 * @ref REXLIB_CUDA_REDUCTION_THREADS threads.
 *
 * @param kept_count Kept elements.
 * @param reduced_count Elements folded into each.
 * @param source What is folded.
 * @param order How the threads go through a tile; rows first whenever a
 * lane has a single row.
 * @return reduction_pass The pass, whose sink is the outputs, without
 * accumulating, with a fold count of @p reduced_count.
 */
reduction_pass make_reduction_pass(
	std::uint64_t kept_count,
	std::uint64_t reduced_count,
	reduction_source source,
	reduction_order order = reduction_order::rows_first
) noexcept;

/**
 * @brief Size the grid of a pass.
 *
 * A block per work item, until the grid would hold more blocks than
 * @ref REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR for each multiprocessor or than
 * the device takes; past that each block takes several work items.
 *
 * @param pass The pass.
 * @param profile The profile of the device.
 * @return unsigned The number of blocks. Zero when there are no kept
 * elements.
 */
unsigned make_reduction_grid_size(
	const reduction_pass &pass,
	const device_profile &profile
) noexcept;

} // namespace cuda
} // namespace rexlib
