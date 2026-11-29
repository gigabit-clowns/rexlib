// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/floating_point.hpp>

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/ops/floating_point/copysign_operation.hpp>
#include <rexlib/ops/floating_point/sign_bit_operation.hpp>

namespace rexlib
{

array sign_bit(
	const_array_ref x,
	const execution_context &context,
	array *out
)
{
	return execute_unary(ops::sign_bit_operation(), x, context, out);
}

array copysign(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out
)
{
	return execute_binary(ops::copysign_operation(), x, y, context, out);
}

} // namespace rexlib
