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
 * @brief Divide the elements of two input arrays into an output array.
 *
 * Every type but boolean is admitted, division not being defined on it. The
 * quotient of two integers is rounded towards zero and wraps to their type,
 * and an integer divided by zero gives zero. A complex dividend and a real
 * divisor of its precision give a complex quotient: each part of the dividend
 * divided by the divisor.
 */
REXLIB_DECLARE_OPERATION(
	divide,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("dividend", "divisor"),
	binary_elementwise_shape_rule,
	type_rule_alternatives<
		binary_homogeneous_rule<
			domain_difference<any_type_domain, boolean_type_domain>
		>,
		binary_complex_by_real_rule
	>
);

} // namespace ops
} // namespace rexlib
