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
 * @brief Raise the elements of an array to the power of another.
 *
 * The power of integers wraps to their type. With a negative exponent it is
 * the power truncated towards zero: one for a base of one, plus or minus
 * one for a base of minus one, and zero for every other base, zero
 * included.
 */
REXLIB_DECLARE_OPERATION(
	power,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("base", "exponent"),
	binary_elementwise_shape_rule,
	binary_homogeneous_rule<arithmetic_type_domain>
);

} // namespace ops
} // namespace rexlib
