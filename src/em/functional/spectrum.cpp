// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/functional/spectrum.hpp>

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>

namespace rexlib
{
namespace em
{

array half_spectrum_radial_average_2d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		half_spectrum_radial_average_2d_operation(),
		spectrum,
		context,
		out
	);
}

array half_spectrum_radial_average_3d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		half_spectrum_radial_average_3d_operation(),
		spectrum,
		context,
		out
	);
}

array radial_half_spectrum_2d(
	const_array_ref profile,
	std::size_t extent,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		radial_half_spectrum_2d_operation(extent),
		profile,
		context,
		out
	);
}

array radial_half_spectrum_3d(
	const_array_ref profile,
	std::size_t extent,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		radial_half_spectrum_3d_operation(extent),
		profile,
		context,
		out
	);
}

array resize_half_spectrum_2d(
	const_array_ref spectrum,
	std::size_t extent,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		resize_half_spectrum_2d_operation(extent),
		spectrum,
		context,
		out
	);
}

array resize_half_spectrum_3d(
	const_array_ref spectrum,
	std::size_t extent,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		resize_half_spectrum_3d_operation(extent),
		spectrum,
		context,
		out
	);
}

array translate_half_spectrum_2d(
	const_array_ref spectrum,
	const_array_ref shift,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		translate_half_spectrum_2d_operation(),
		spectrum,
		shift,
		context,
		out
	);
}

} // namespace em
} // namespace rexlib
