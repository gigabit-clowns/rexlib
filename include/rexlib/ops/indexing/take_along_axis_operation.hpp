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
 * @brief Take the elements of an array at the positions another array
 * holds along one axis.
 *
 * Along the axis the value holds n elements, at least one, and the result
 * has the extent of the indices. The other axes of the value and of the
 * indices are batch dimensions, broadcast between them. Element j of the
 * result along the axis is the element c(i) of the value along it, where i
 * is element j of the indices and
 *
 *     c(i) = clamp(i < 0 ? i + n : i, 0, n - 1)
 *
 * So an index below zero counts from the end, and an index that is still
 * outside [0, n) takes the nearest end.
 *
 * The value has any type, which the result keeps. The indices are int64.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	take_along_axis,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value", "indices"),
	indexed_axis_shape_rule,
	axis_selection,
	keyed_unary_homogeneous_rule<any_type_domain, numerical_type::int64>
);

} // namespace ops
} // namespace rexlib
