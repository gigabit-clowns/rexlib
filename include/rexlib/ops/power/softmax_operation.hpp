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
 * @brief Divide the exponential of each element by the sum of the
 * exponentials along the axes the operation names.
 *
 * The result is exp(value) / sum(exp(value)), with the sum taken over the
 * named axes. The exponentials are taken relative to the largest element
 * along those axes, so they do not overflow, and the results along them add
 * up to one.
 *
 * Where the elements along the named axes hold +inf or a NaN, or are all
 * -inf, every result along them is NaN.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	softmax,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	axiswise_shape_rule,
	axis_selection,
	unary_homogeneous_rule<floating_point_type_domain>
);

} // namespace ops
} // namespace rexlib
