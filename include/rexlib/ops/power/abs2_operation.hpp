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
 * @brief Compute the squared modulus of each element of the input array.
 *
 * The output has the real counterpart of the input type, so the squared
 * modulus of a complex array is a real one.
 */
REXLIB_DECLARE_OPERATION(
	abs2,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	unary_elementwise_shape_rule,
	unary_real_of_rule<arithmetic_type_domain>
);

} // namespace ops
} // namespace rexlib
