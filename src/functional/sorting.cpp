// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/functional/sorting.hpp>

#include "array_axes.hpp"

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/sorting/argsort_operation.hpp>
#include <rexlib/ops/sorting/sort_operation.hpp>
#include <rexlib/ops/sorting/top_k_operation.hpp>

#include <array>

namespace rexlib
{

array sort(
	const_array_ref x,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		ops::sort_operation(
			resolve_axes(x, span<const std::ptrdiff_t>(&axis, 1))
		),
		x,
		context,
		out
	);
}

array argsort(
	const_array_ref x,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		ops::argsort_operation(
			resolve_axes(x, span<const std::ptrdiff_t>(&axis, 1))
		),
		x,
		context,
		out
	);
}

std::pair<array, array> top_k(
	const_array_ref x,
	std::size_t k,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *values_out,
	array *indices_out
)
{
	std::array<array, 2> outputs;
	if (values_out)
	{
		outputs[0] = values_out->share();
	}
	if (indices_out)
	{
		outputs[1] = indices_out->share();
	}

	execute_unary(
		ops::top_k_operation(
			resolve_axes(x, span<const std::ptrdiff_t>(&axis, 1)),
			k
		),
		make_span(outputs),
		x,
		context
	);

	return std::make_pair(
		std::move(outputs[0]),
		std::move(outputs[1])
	);
}

} // namespace rexlib
