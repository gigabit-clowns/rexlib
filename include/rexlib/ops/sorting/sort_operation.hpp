// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/ops/ops_component.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

namespace rexlib
{
namespace ops
{

/**
 * @brief Sort the elements of an array along one axis.
 *
 * The other axes are batch dimensions. The result holds the elements of
 * the value along the axis in increasing order.
 *
 * A not-a-number goes after every number. Elements that compare equal,
 * such as zeros of opposite signs, keep the order they have in the value,
 * and so do the not-a-numbers. It is the reverse of the order of top_k,
 * but for equal elements, of which the one at the smaller position comes
 * first in both.
 *
 * The value has any type but a complex one, which the result keeps.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	sort,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	single_axis_shape_rule,
	axis_selection,
	unary_homogeneous_rule<
		domain_difference<any_type_domain, complex_type_domain>
	>
);

} // namespace ops
} // namespace rexlib
