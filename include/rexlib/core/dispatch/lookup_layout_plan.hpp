// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class operand_descriptor;

/**
 * @brief The iteration over every element of the outputs in which some
 * inputs are looked up instead of walked.
 *
 * One layout walks the batch axes and the core axes of the result together.
 * The outputs and the inputs carrying the core of the outputs are walked
 * element by element. An input with a core of its own is not walked along
 * that core: at every element the layout places it at the first element of
 * its core in the batch element the element belongs to. The core is kept
 * as a layout of its own, its extents and strides.
 *
 * A core of its own lies where the shape rule places the cores: on the
 * trailing axes of the input, or on the core axes of the frame when the
 * operation names them, the input aligned to the end of the frame.
 *
 * After the inputs the layout holds the counters a backend asked for. A
 * counter is a @ref make_counter_layout over some axes of the frame: its
 * offset is the position of the element along them, whatever order the
 * axes are walked in.
 */
class lookup_layout_plan
{
public:
	/**
	 * @brief Plan the iteration.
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
	 * @param counters The axes of the frame each counter counts, ascending.
	 * The counters are added to the layout after the inputs, in this order.
	 * @throws std::invalid_argument When there is no output, when the cores
	 * do not match the inputs, when an input with a core of its own leads it
	 * with a run of axes or does not have its axes, when an operand does not
	 * broadcast to the frame, or when a counter counts its axes out of order
	 * or one twice.
	 * @throws std::out_of_range When a counter counts an axis that is not
	 * within the rank of the frame.
	 */
	REXLIB_API
	lookup_layout_plan(
		const core_frame &frame,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const core_dimensions_descriptor> input_cores,
		core_placement placement,
		span<const std::size_t> core_inputs,
		span<const std::vector<std::size_t>> counters =
			span<const std::vector<std::size_t>>()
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
	 * @return const joint_layout& The layout. Its operands are the outputs,
	 * in order, then the inputs, in order, then the counters.
	 */
	REXLIB_API
	const joint_layout& get_layout() const noexcept;

	/**
	 * @brief Hand the layout over.
	 *
	 * @return joint_layout The layout, moved from the plan.
	 */
	REXLIB_API
	joint_layout release_layout() noexcept;

	/**
	 * @brief Get the core of its own of an input.
	 *
	 * @param input The index of the input, below the number of inputs.
	 * @return const strided_layout& The core: its extents and strides, in
	 * the order of the axes of the input, at offset zero. It has no axes
	 * for an input carrying the core of the outputs.
	 */
	REXLIB_API
	const strided_layout& get_input_core(std::size_t input) const noexcept;

private:
	joint_layout m_layout;
	std::vector<strided_layout> m_input_cores;
};

} // namespace rexlib
