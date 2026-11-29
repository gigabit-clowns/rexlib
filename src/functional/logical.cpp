// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/logical.hpp>

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/ops/logical/is_finite_operation.hpp>
#include <rexlib/ops/logical/is_inf_operation.hpp>
#include <rexlib/ops/logical/is_nan_operation.hpp>
#include <rexlib/ops/logical/logical_and_operation.hpp>
#include <rexlib/ops/logical/logical_not_operation.hpp>
#include <rexlib/ops/logical/logical_or_operation.hpp>
#include <rexlib/ops/logical/logical_xor_operation.hpp>

namespace rexlib
{

array logical_and(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return execute_binary(ops::logical_and_operation(), x, y, context, out);
}

array logical_or(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return execute_binary(ops::logical_or_operation(), x, y, context, out);
}

array logical_xor(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return execute_binary(ops::logical_xor_operation(), x, y, context, out);
}

array logical_not(
	const_array_ref x,
	const execution_context &context,
	array *out
)
{
	return execute_unary(ops::logical_not_operation(), x, context, out);
}

array is_nan(
	const_array_ref x,
	const execution_context &context,
	array *out
)
{
	return execute_unary(ops::is_nan_operation(), x, context, out);
}

array is_inf(
	const_array_ref x,
	const execution_context &context,
	array *out
)
{
	return execute_unary(ops::is_inf_operation(), x, context, out);
}

array is_finite(
	const_array_ref x,
	const execution_context &context,
	array *out
)
{
	return execute_unary(ops::is_finite_operation(), x, context, out);
}

} // namespace rexlib
