// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/functional/projection.hpp>

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

namespace rexlib
{
namespace em
{

array extract_slices(
	const_array_ref volume,
	const_array_ref transforms,
	const_array_ref radial_weights,
	std::size_t extent,
	const gridding_window &window,
	const execution_context &context,
	array *out
)
{
	return extract_slices(
		volume,
		transforms,
		radial_weights,
		extent,
		window,
		weight_precision::exact,
		context,
		out
	);
}

array extract_slices(
	const_array_ref volume,
	const_array_ref transforms,
	const_array_ref radial_weights,
	std::size_t extent,
	const gridding_window &window,
	weight_precision precision,
	const execution_context &context,
	array *out
)
{
	return execute_ternary(
		extract_slices_operation(extent, window, precision),
		volume,
		transforms,
		radial_weights,
		context,
		out
	);
}

} // namespace em
} // namespace rexlib
