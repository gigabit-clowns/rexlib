// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{

class execution_context;

/**
 * @brief Select the largest elements of an array along one axis.
 *
 * Along the axis @p x holds n elements and both results hold @p k. The
 * values are the @p k largest elements of @p x along the axis, in
 * decreasing order. The indices are their positions along the axis.
 *
 * Among equal elements the one at the smaller position comes first. A
 * not-a-number counts as larger than every number, as in @ref argmax.
 *
 * @param x The array to select from. It has any type but a complex one.
 * @param k The number of elements to select along the axis, at most n.
 * Zero gives results without elements.
 * @param axis The axis to select along. Negative values refer to axes from
 * the end.
 * @param context The execution context used for dispatching.
 * @param values_out Optional output parameter to be re-used for the values.
 * @param indices_out Optional output parameter to be re-used for the
 * indices.
 * @return std::pair<array, array> The values, of the type of @p x, and the
 * indices, an int64 array.
 * @throws std::out_of_range When @p x does not have the axis.
 * @throws std::invalid_argument When @p k is more than n.
 *
 * @see take_along_axis
 */
REXLIB_API
std::pair<array, array> top_k(
	const_array_ref x,
	std::size_t k,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *values_out = nullptr,
	array *indices_out = nullptr
);

} // namespace rexlib
