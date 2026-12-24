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

/**
 * @brief Add the elements of an array into another at the positions a third
 * holds along one axis.
 *
 * Along the axis @p x and the result hold n elements, at least one, and
 * @p indices and @p values share an extent of their own. The result is
 * @p x with every element j of @p values along the axis added to the
 * element c(i) along it, where i is element j of @p indices and
 *
 *     c(i) = clamp(i < 0 ? i + n : i, 0, n - 1)
 *
 * An index below zero counts from the end. An index that is still outside
 * [0, n) takes the nearest end.
 *
 * Elements that share a position are added one after another, in the order
 * they have along the axis, each sum rounded to the type of @p x. Pass
 * @p x as @p out to update it in place. Any other overlap between @p out
 * and an input gives unspecified values.
 *
 * @param x The array to add into.
 * @param indices The positions along the axis, an int64 array.
 * @param values The elements to add, of the type of @p x.
 * @param axis The axis to add along. Negative values refer to axes from
 * the end.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The sums, of the type of @p x.
 *
 * @note The other axes of the inputs are broadcast together, so one line
 * of indices serves every line of @p values, and several lines of values
 * may be added to copies of one line of @p x, each to its own.
 */
REXLIB_API
array add_along_axis(
	const_array_ref x,
	const_array_ref indices,
	const_array_ref values,
	std::ptrdiff_t axis,
	const execution_context &context,
	array *out = nullptr
);

} // namespace rexlib
