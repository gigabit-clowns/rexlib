// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/roll_axis_shift.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <vector>

namespace rexlib
{

class operand_descriptor;

/**
 * @brief The blocks a cyclic shift of some axes decomposes into, each a
 * plain copy that does not wrap.
 *
 * A shift along one axis copies a run from the tail of the input into the
 * head of the output, and a run from the head of the input into the tail of
 * the output; neither run wraps on its own. Shifting several axes at once
 * combines these choices independently, one of two per shifted axis, so the
 * whole shift decomposes into `2^k` blocks for `k` shifted axes. The blocks
 * cover the output once, without overlapping.
 *
 * A shift is reduced modulo the extent of its axis, and an axis it then
 * leaves as it is, or one without elements, is not shifted.
 */
class roll_layout_plan
{
public:
	/**
	 * @brief Plan the blocks.
	 *
	 * @param output_descriptor The descriptor of the output.
	 * @param input_descriptor The descriptor of the input, with the extents
	 * of the output: a cyclic shift does not change shape.
	 * @param shifts The shifts, at most one per axis.
	 * @throws std::invalid_argument When the input does not have the extents
	 * of the output, or when two shifts name the same axis.
	 * @throws std::out_of_range When a shift names an axis that is not
	 * within the rank of the output.
	 */
	REXLIB_API
	roll_layout_plan(
		const operand_descriptor &output_descriptor,
		const operand_descriptor &input_descriptor,
		span<const roll_axis_shift> shifts
	);

	roll_layout_plan(const roll_layout_plan &other) = delete;
	roll_layout_plan(roll_layout_plan &&other) noexcept = default;
	~roll_layout_plan() = default;

	roll_layout_plan& operator=(const roll_layout_plan &other) = delete;
	roll_layout_plan& operator=(roll_layout_plan &&other) noexcept = default;

	/**
	 * @brief Get the blocks.
	 *
	 * @return span<const joint_layout> One layout per block, the output
	 * first and the input second, each reordered and coalesced. One block,
	 * the whole array, when no axis is shifted.
	 */
	REXLIB_API
	span<const joint_layout> get_blocks() const noexcept;

	/**
	 * @brief Hand the blocks over.
	 *
	 * @return std::vector<joint_layout> The blocks, moved from the plan.
	 */
	REXLIB_API
	std::vector<joint_layout> release_blocks() noexcept;

private:
	std::vector<joint_layout> m_blocks;
};

} // namespace rexlib
