// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class operand_descriptor;

namespace cpu
{

/**
 * @brief Plans a loop over every element of the outputs in which some
 * inputs are looked up instead of walked.
 *
 * One layout walks the batch axes and the core axes of the result together.
 * The outputs and the inputs carrying the core of the outputs are walked
 * element by element. An input with a core of its own is not walked along
 * that core: at every element the layout places it at the first element of
 * its core in the batch element the element belongs to. The core is kept
 * as its extents and strides.
 *
 * A core of its own lies where the shape rule places the cores, as
 * split_own_core describes.
 *
 * @see lookup_program_builder
 */
class lookup_layout_plan
{
public:
	/**
	 * @brief Plan the loop.
	 *
	 * @param frame The core axes and the batch axes of the result.
	 * @param output_descriptors Descriptors of the outputs. Every output
	 * has the extents of the frame.
	 * @param input_descriptors Descriptors of the inputs.
	 * @param input_cores The core of every input, as the shape rule declares
	 * it.
	 * @param placement Where the shape rule places the cores.
	 * @param core_inputs The inputs carrying the core of the outputs,
	 * ascending. An empty core marks one broadcast against the batch axes.
	 * Every other input has a core of its own.
	 * @pre There is an output, there is a core per input, and an input with a
	 * core of its own does not lead it with a run of axes and has its axes:
	 * the operation's rule guarantees all of it.
	 * @throws std::invalid_argument When an operand does not broadcast to
	 * the frame.
	 */
	lookup_layout_plan(
		const core_frame &frame,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const core_dimensions_descriptor> input_cores,
		core_placement placement,
		span<const std::size_t> core_inputs
	);
	lookup_layout_plan(const lookup_layout_plan &other) = delete;
	lookup_layout_plan(lookup_layout_plan &&other) noexcept = default;
	~lookup_layout_plan() = default;

	lookup_layout_plan& operator=(const lookup_layout_plan &other) = delete;
	lookup_layout_plan&
	operator=(lookup_layout_plan &&other) noexcept = default;

	/**
	 * @brief Get the layout over every axis of the result.
	 *
	 * Its operands are the outputs, in order, followed by the inputs, in
	 * order.
	 *
	 * @return const joint_layout& The layout.
	 */
	const joint_layout& get_layout() const noexcept;

	/**
	 * @brief Hand the layout over.
	 *
	 * @return joint_layout The layout, moved from the plan.
	 */
	joint_layout release_layout() noexcept;

	/**
	 * @brief Get the core of its own of an input.
	 *
	 * @param input The index of the input.
	 * @return const operand_core& The core. It has no axes for an input
	 * carrying the core of the outputs.
	 */
	const operand_core& get_input_core(std::size_t input) const noexcept;

private:
	joint_layout m_layout;
	std::vector<operand_core> m_input_cores;
};

} // namespace cpu
} // namespace rexlib
