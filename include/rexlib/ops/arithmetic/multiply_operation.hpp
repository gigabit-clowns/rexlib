// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/core/operation/type_rule/type_rule_alternatives.hpp>
#include <rexlib/ops/ops_component.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

namespace rexlib
{
namespace ops
{

/**
 * @brief Multiply the elements of two input arrays into an output array.
 *
 * Boolean operands are multiplied as a conjunction. A complex operand and a
 * real one of its precision, in either order, give a complex product: each
 * part of the complex one times the real one.
 */
REXLIB_DECLARE_OPERATION(
	multiply,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("left", "right"),
	binary_elementwise_shape_rule,
	type_rule_alternatives<
		binary_homogeneous_rule<>,
		binary_complex_by_real_rule,
		binary_real_by_complex_rule
	>
);

} // namespace ops
} // namespace rexlib
