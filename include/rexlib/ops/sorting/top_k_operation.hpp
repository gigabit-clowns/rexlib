// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/ops/ops_component.hpp>
#include <rexlib/ops/parameters/axis_element_count.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

namespace rexlib
{
namespace ops
{

/**
 * @brief Select the largest elements of an array along one axis.
 *
 * Along the axis the value holds n elements and both outputs hold k, the
 * count of the operation, which is at most n. The other axes are batch
 * dimensions. The values are the k largest elements of the value along the
 * axis, in decreasing order, and the indices are their positions along it.
 *
 * Among equal elements the one at the smaller position comes first. A
 * not-a-number counts as larger than every number, as in argmax.
 *
 * The value has any type but a complex one, which the values keep. The
 * indices are int64.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	top_k,
	ops_component,
	REXLIB_OPERANDS("values", "indices"),
	REXLIB_OPERANDS("value"),
	bounded_axis_shape_rule,
	axis_element_count,
	unary_indexed_pair_rule<
		domain_difference<any_type_domain, complex_type_domain>
	>
);

} // namespace ops
} // namespace rexlib
