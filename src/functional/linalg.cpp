// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/linalg.hpp>

#include "array_axes.hpp"

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/ops/linalg/cross_operation.hpp>
#include <rexlib/ops/linalg/matmul_operation.hpp>
#include <rexlib/ops/linalg/matvec_operation.hpp>
#include <rexlib/ops/linalg/vecdot_operation.hpp>
#include <rexlib/ops/linalg/vecmat_operation.hpp>

namespace rexlib
{

array matmul(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return execute_binary(ops::matmul_operation(), x, y, context, out);
}

array matvec(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return execute_binary(ops::matvec_operation(), x, y, context, out);
}

array vecmat(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return execute_binary(ops::vecmat_operation(), x, y, context, out);
}

array vecdot(
	const_array_ref x,
	const_array_ref y,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		ops::vecdot_operation(
			ops::axis_list(1, resolve_broadcast_axis(x, y, axis))
		),
		x,
		y,
		context,
		out
	);
}

array vecdot(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return vecdot(x, y, -1, context, out);
}

array cross(
	const_array_ref x,
	const_array_ref y,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		ops::cross_operation(
			ops::axis_list(1, resolve_broadcast_axis(x, y, axis))
		),
		x,
		y,
		context,
		out
	);
}

array cross(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return cross(x, y, -1, context, out);
}

} // namespace rexlib
