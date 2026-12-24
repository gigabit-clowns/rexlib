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
 * @brief Add the elements of an array into another at the positions a third
 * holds along one axis.
 *
 * Along the axis the value and the result hold n elements, at least one,
 * and the indices and the addends share an extent m of their own. The other
 * axes of the inputs are batch dimensions, broadcast between them. The
 * result starts as the value. Then, for j from 0 to m - 1, element j of the
 * addends along the axis is added to the element c(i) of the result along
 * it, where i is element j of the indices and
 *
 *     c(i) = clamp(i < 0 ? i + n : i, 0, n - 1)
 *
 * So an index below zero counts from the end, and an index that is still
 * outside [0, n) takes the nearest end.
 *
 * Addends that share a position are added one after another, in ascending
 * order of j, and every sum is rounded to the element type. The result is
 * therefore the same to the last bit every time.
 *
 * Passing the value as the output updates it in place. Any other overlap
 * between the output and an input gives unspecified values.
 *
 * Every type add accepts is admitted, and booleans are added as a
 * disjunction. The value, the addends and the result share it. The indices
 * are int64.
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	add_along_axis,
	ops_component,
	REXLIB_OPERANDS("result"),
	REXLIB_OPERANDS("value", "indices", "addends"),
	scattered_axis_shape_rule,
	axis_selection,
	keyed_binary_homogeneous_rule<any_type_domain, numerical_type::int64>
);

} // namespace ops
} // namespace rexlib
