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
 * @brief Locate the elements of an array along one axis in increasing
 * order.
 *
 * The other axes are batch dimensions. The indices are the positions along
 * the axis of the elements of the value, in the order sort puts them:
 * element i of sort is the element of the value at index i.
 *
 * A not-a-number goes after every number, and among equal elements the one
 * at the smaller position comes first.
 *
 * The value has any type but a complex one. The indices are int64.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	argsort,
	ops_component,
	REXLIB_OPERANDS("indices"),
	REXLIB_OPERANDS("value"),
	single_axis_shape_rule,
	axis_selection,
	unary_fixed_output_rule<
		numerical_type::int64,
		domain_difference<any_type_domain, complex_type_domain>
	>
);

} // namespace ops
} // namespace rexlib
