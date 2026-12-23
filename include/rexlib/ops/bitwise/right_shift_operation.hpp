// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/ops/ops_component.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

namespace rexlib
{
namespace ops
{

/**
 * @brief Shift the bits of an array rightwards.
 *
 * Only integers are admitted. Under a homogeneous rule the count
 * carries the operand type, and a boolean or character shift
 * count is not a quantity that means anything.
 *
 * A signed integer is filled with copies of its sign bit. A count that is
 * negative or not less than the bits of the type shifts every bit out,
 * which leaves minus one for a negative value and zero for any other.
 */
REXLIB_DECLARE_OPERATION(
	right_shift,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value", "count"),
	binary_elementwise_shape_rule,
	binary_homogeneous_rule<integral_type_domain>
);

} // namespace ops
} // namespace rexlib
