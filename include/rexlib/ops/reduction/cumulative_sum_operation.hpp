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
 * @brief Add the elements of the input array along one axis, keeping
 * every partial sum.
 *
 * Element i of the result along the axis is the sum of the elements 0 to i
 * of the input along it. The elements are added in that order, in the
 * element type.
 *
 * Every type sum accepts is admitted, and the result keeps the type of the
 * input.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	cumulative_sum,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	single_axis_shape_rule,
	axis_selection,
	unary_homogeneous_rule<>
);

} // namespace ops
} // namespace rexlib
