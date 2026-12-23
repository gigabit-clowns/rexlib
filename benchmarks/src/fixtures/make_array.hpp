// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <fixtures/conformance_fixture.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/transfer.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

/**
 * @brief Make a contiguous array in the device memory of a context.
 *
 * The array is always a copy, on the CPU too: only a command of the library
 * writes its memory, so a program can keep what it prepares from it from one
 * call to the next.
 *
 * @param extents The extents of the array.
 * @param values Its elements, with the last axis fastest.
 */
template <typename T>
array make_array(
	const execution_context &context,
	const std::vector<std::size_t> &extents,
	const std::vector<T> &values
)
{
	const auto host = make_host_array(
		context,
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type_of<T>::value
		),
		values
	);
	return to_device_copy(host, context);
}

} // namespace rexlib
