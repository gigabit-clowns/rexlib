// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/indexing.hpp>

#include "array_axes.hpp"

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/ops/indexing/add_along_axis_operation.hpp>
#include <rexlib/ops/indexing/take_along_axis_operation.hpp>

namespace rexlib
{

array take_along_axis(
	const_array_ref x,
	const_array_ref indices,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		ops::take_along_axis_operation(
			ops::axis_list(1, resolve_broadcast_axis(x, indices, axis))
		),
		x,
		indices,
		context,
		out
	);
}

array add_along_axis(
	const_array_ref x,
	const_array_ref indices,
	const_array_ref values,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out
)
{
	return execute_ternary(
		ops::add_along_axis_operation(
			ops::axis_list(
				1,
				resolve_broadcast_axis(x, indices, values, axis)
			)
		),
		x,
		indices,
		values,
		context,
		out
	);
}

} // namespace rexlib
