// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <cstddef>

namespace rexlib
{

class execution_context;

/**
 * @brief Take the elements of an array at the positions another array
 * holds along one axis.
 *
 * Along the axis the result has the extent of @p indices, and @p x holds n
 * elements, at least one. Element j of the result along the axis is the
 * element c(i) of @p x along it, where i is element j of @p indices and
 *
 *     c(i) = clamp(i < 0 ? i + n : i, 0, n - 1)
 *
 * An index below zero counts from the end. An index that is still outside
 * [0, n) takes the nearest end.
 *
 * @param x The array to take the elements of.
 * @param indices The positions along the axis, an int64 array.
 * @param axis The axis to take along. Negative values refer to axes from
 * the end.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The elements taken, of the type of @p x.
 *
 * @note The other axes of the inputs are broadcast together, so one line
 * of indices selects from every line of @p x, and several lines of indices
 * select from one line of @p x.
 */
REXLIB_API
array take_along_axis(
	const_array_ref x,
	const_array_ref indices,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out = nullptr
);

} // namespace rexlib
