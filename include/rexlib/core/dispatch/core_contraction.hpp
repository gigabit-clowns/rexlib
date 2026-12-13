// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class shape_rule_descriptor;

/**
 * @brief The inputs of an operation that contracts the cores of its inputs,
 * as the inputs of a reduction.
 *
 * The shape rule names every core axis by its extent variable. A variable
 * of the core of an input that the core of the output does not name is
 * contracted: the output is the sum, over every position along the
 * contracted variables, of the product of the inputs there, as for
 * `matmul`, `matvec` and `vecmat`.
 *
 * The space of the reduction is the axes of the output followed by one axis
 * per contracted variable, in the order the inputs first name them. Each
 * input is seen over that space: its batch axes aligned to the end of the
 * batch axes of the output, each axis of its core where the variable of
 * the axis lies, and one element, with a stride of zero, along every axis
 * it does not have. The output keeps its axes, and the contracted ones are
 * reduced.
 */
class core_contraction
{
public:
	/**
	 * @brief See the inputs of a contraction over its space.
	 *
	 * @param output_descriptors The output, one, with the extents the shape
	 * rule gives it.
	 * @param input_descriptors The inputs.
	 * @param rule The shape rule of the operation. It places the cores on
	 * the trailing axes, and no core has a run.
	 * @throws std::invalid_argument When there is not exactly one output,
	 * when the inputs are not as many as the cores of the rule, when the
	 * rule places its cores otherwise or a core has a run, or when an
	 * operand has fewer axes than its core or an input more batch axes
	 * than the output.
	 */
	REXLIB_API
	core_contraction(
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		const shape_rule_descriptor &rule
	);

	/**
	 * @brief Get the inputs seen over the space of the reduction.
	 *
	 * @return span<const operand_descriptor> One per input, in order, each
	 * with the rank of the space.
	 */
	REXLIB_API
	span<const operand_descriptor> get_inputs() const noexcept;

	/**
	 * @brief Get the axes of the space that are reduced.
	 *
	 * @return span<const std::size_t> The contracted axes, the last ones
	 * of the space, ascending.
	 */
	REXLIB_API
	span<const std::size_t> get_axes() const noexcept;

private:
	std::vector<operand_descriptor> m_inputs;
	std::vector<std::size_t> m_axes;
};

} // namespace rexlib
