// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/ops/ops_component.hpp>
#include <rexlib/ops/parameters/reduction_axes.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

namespace rexlib
{
namespace ops
{

/**
 * @brief Compute the logarithm of the sum of the exponentials of the
 * elements along the reduced axes.
 *
 * The result is log(sum(exp(value))). It is finite whenever the elements
 * are: the exponentials are taken relative to the largest element, so they
 * do not overflow.
 *
 * An element that is -inf adds nothing. A reduction over no element, or
 * over elements that are all -inf, gives -inf. A NaN element gives NaN.
 * Otherwise an element that is +inf gives +inf. One element gives that
 * element.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	logsumexp,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value"),
	reduction_shape_rule,
	reduction_axes,
	unary_homogeneous_rule<floating_point_type_domain>
);

} // namespace ops
} // namespace rexlib
