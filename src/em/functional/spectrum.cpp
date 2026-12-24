// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/functional/spectrum.hpp>

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>
#include <rexlib/functional/creation.hpp>

#include <array>
#include <utility>

namespace rexlib
{
namespace em
{

namespace
{

/**
 * @brief Make the array of a value per frequency shell and count into it.
 *
 * @tparam Op The operation, constructed from the extent of the signal.
 */
template <typename Op>
array make_radial_count(
	std::size_t extent,
	numerical_type data_type,
	memory_resource_affinity affinity,
	const execution_context &context,
	array *out
)
{
	const Op operation(extent);
	const std::array<std::size_t, 1> extents = { extent / 2 + 1 };
	std::array<array, 1> outputs = {
		empty(
			make_contiguous_array_descriptor(make_span(extents), data_type),
			affinity,
			context,
			out
		)
	};

	execute(operation, make_span(outputs), {}, context);

	return std::move(outputs[0]);
}

} // anonymous namespace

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

array half_spectrum_radial_count_2d(
	std::size_t extent,
	numerical_type data_type,
	memory_resource_affinity affinity,
	const execution_context &context,
	array *out
)
{
	return make_radial_count<half_spectrum_radial_count_2d_operation>(
		extent,
		data_type,
		affinity,
		context,
		out
	);
}

array half_spectrum_radial_count_3d(
	std::size_t extent,
	numerical_type data_type,
	memory_resource_affinity affinity,
	const execution_context &context,
	array *out
)
{
	return make_radial_count<half_spectrum_radial_count_3d_operation>(
		extent,
		data_type,
		affinity,
		context,
		out
	);
}

array half_spectrum_radial_power_2d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		half_spectrum_radial_power_2d_operation(),
		spectrum,
		context,
		out
	);
}

array half_spectrum_radial_power_3d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out
)
{
	return execute_unary(
		half_spectrum_radial_power_3d_operation(),
		spectrum,
		context,
		out
	);
}

array half_spectrum_radial_cross_power_2d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		half_spectrum_radial_cross_power_2d_operation(),
		a,
		b,
		context,
		out
	);
}

array half_spectrum_radial_cross_power_3d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		half_spectrum_radial_cross_power_3d_operation(),
		a,
		b,
		context,
		out
	);
}

array half_spectrum_radial_correlation_2d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		half_spectrum_radial_correlation_2d_operation(),
		a,
		b,
		context,
		out
	);
}

array half_spectrum_radial_correlation_3d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out
)
{
	return execute_binary(
		half_spectrum_radial_correlation_3d_operation(),
		a,
		b,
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
