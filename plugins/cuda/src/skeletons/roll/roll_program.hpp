// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../hardware/stream_program.hpp"
#include "../../loops/kernel_layout.hpp"
#include "../../programs/assignment/copy/copy_launch_table.hpp"

#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Shifts its input cyclically along some axes into its output, as
 * blocks that each copy without wrapping.
 *
 * Each block is copied by the copy kernel, one launch for the innermost
 * axes of the block and the host walking the others, the blocks one after
 * the other in stream order. The blocks write separate elements of the
 * output.
 */
class roll_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct a program.
	 *
	 * @param blocks The layout of each block, the output first and the input
	 * second.
	 * @param launcher The copy kernel, of the element type of the operands
	 * into itself. Not null.
	 */
	roll_program(std::vector<kernel_layout> blocks, copy_launcher launcher);

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	std::vector<kernel_layout> m_blocks;
	copy_launcher m_launcher;
};

} // namespace cuda
} // namespace rexlib
