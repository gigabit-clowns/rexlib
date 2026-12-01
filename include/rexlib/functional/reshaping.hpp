// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <rexlib/core/span.hpp>

#include <cstddef>

/**
 * @file reshaping.hpp
 * @brief Functions that rearrange the axes of an array.
 *
 * A reshaping function returns the elements of its input arranged along
 * other axes, without changing their values. Every function here except
 * the @ref reshape and @ref flatten families is a view: the result shares
 * the storage of the input and is described by a new layout, so nothing is
 * allocated, no element is touched and no execution context is needed.
 * Writing through such a result writes through the input. Each view comes
 * in two overloads, as @ref subarray does: one taking a mutable array and
 * returning a mutable view, and one returning a read-only view.
 *
 * @ref reshape and @ref flatten return a view when the layout of the input
 * allows it and a copy otherwise; @ref reshape_copy and @ref flatten_copy
 * always copy.
 */

namespace rexlib
{

class execution_context;

/**
 * @brief Reverse the order of the axes of an array.
 *
 * @param x The array to view. Its storage outlives the result, which shares
 * ownership of it.
 * @return array A view of @p x with its axes reversed.
 * @throws std::invalid_argument If @p x is not initialized.
 */
REXLIB_API
array transpose(array &x);

/**
 * @brief Reverse the order of the axes of an array, read-only.
 *
 * @param x The array to view.
 * @return const_array A read-only view of @p x with its axes reversed.
 * @throws std::invalid_argument If @p x is not initialized.
 */
REXLIB_API
const_array transpose(const_array_ref x);

/**
 * @brief Reorder the axes of an array.
 *
 * Axis i of the result is axis order[i] of @p x.
 *
 * @param x The array to view.
 * @param order The new order of the axes. Must name every axis in
 * [0, rank) exactly once.
 * @return array A view of @p x with its axes reordered.
 * @throws std::invalid_argument If @p x is not initialized or @p order is
 * not a permutation of its axes.
 */
REXLIB_API
array permute_axes(array &x, span<const std::size_t> order);

/**
 * @brief Reorder the axes of an array, read-only.
 *
 * @param x The array to view.
 * @param order The new order of the axes. Must name every axis in
 * [0, rank) exactly once.
 * @return const_array A read-only view of @p x with its axes reordered.
 * @throws std::invalid_argument If @p x is not initialized or @p order is
 * not a permutation of its axes.
 */
REXLIB_API
const_array permute_axes(const_array_ref x, span<const std::size_t> order);

/**
 * @brief Exchange two axes of an array.
 *
 * @param x The array to view.
 * @param axis1 The first axis. Must be in [-rank, rank).
 * @param axis2 The second axis. Must be in [-rank, rank).
 * @return array A view of @p x with both axes exchanged.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
array swap_axes(array &x, std::ptrdiff_t axis1, std::ptrdiff_t axis2);

/**
 * @brief Exchange two axes of an array, read-only.
 *
 * @param x The array to view.
 * @param axis1 The first axis. Must be in [-rank, rank).
 * @param axis2 The second axis. Must be in [-rank, rank).
 * @return const_array A read-only view of @p x with both axes exchanged.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
const_array swap_axes(
	const_array_ref x,
	std::ptrdiff_t axis1,
	std::ptrdiff_t axis2
);

/**
 * @brief Transpose the matrices held in the last two axes of an array.
 *
 * Equivalent to swap_axes(x, -2, -1).
 *
 * @param x The array to view. Must have at least two axes.
 * @return array A view of @p x with its last two axes exchanged.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If @p x has fewer than two axes.
 */
REXLIB_API
array matrix_transpose(array &x);

/**
 * @brief Transpose the matrices held in the last two axes of an array,
 * read-only.
 *
 * @param x The array to view. Must have at least two axes.
 * @return const_array A read-only view of @p x with its last two axes
 * exchanged.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If @p x has fewer than two axes.
 */
REXLIB_API
const_array matrix_transpose(const_array_ref x);

/**
 * @brief Move one axis of an array to another position.
 *
 * The other axes keep their relative order.
 *
 * @param x The array to view.
 * @param source The axis to move. Must be in [-rank, rank).
 * @param destination Its position in the result. Must be in [-rank, rank).
 * @return array A view of @p x with the axis moved.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
array move_axis(array &x, std::ptrdiff_t source, std::ptrdiff_t destination);

/**
 * @brief Move one axis of an array to another position, read-only.
 *
 * @param x The array to view.
 * @param source The axis to move. Must be in [-rank, rank).
 * @param destination Its position in the result. Must be in [-rank, rank).
 * @return const_array A read-only view of @p x with the axis moved.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
const_array move_axis(
	const_array_ref x,
	std::ptrdiff_t source,
	std::ptrdiff_t destination
);

/**
 * @brief View the diagonal of the matrices spanned by two axes of an array.
 *
 * Both axes are removed and the diagonal is appended as the last axis, its
 * extent being the smaller of theirs.
 *
 * @param x The array to view.
 * @param axis1 The first axis of the matrices. Must be in [-rank, rank).
 * @param axis2 The second axis of the matrices. Must be in [-rank, rank)
 * and differ from @p axis1.
 * @return array A view of the diagonals of @p x.
 * @throws std::invalid_argument If @p x is not initialized or both axes are
 * the same.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
array matrix_diagonal(
	array &x,
	std::ptrdiff_t axis1 = -2,
	std::ptrdiff_t axis2 = -1
);

/**
 * @brief View the diagonal of the matrices spanned by two axes of an array,
 * read-only.
 *
 * @param x The array to view.
 * @param axis1 The first axis of the matrices. Must be in [-rank, rank).
 * @param axis2 The second axis of the matrices. Must be in [-rank, rank)
 * and differ from @p axis1.
 * @return const_array A read-only view of the diagonals of @p x.
 * @throws std::invalid_argument If @p x is not initialized or both axes are
 * the same.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
const_array matrix_diagonal(
	const_array_ref x,
	std::ptrdiff_t axis1 = -2,
	std::ptrdiff_t axis2 = -1
);

/**
 * @brief Remove every axis of extent one from an array.
 *
 * @param x The array to view.
 * @return array A view of @p x without its axes of extent one.
 * @throws std::invalid_argument If @p x is not initialized.
 */
REXLIB_API
array squeeze(array &x);

/**
 * @brief Remove every axis of extent one from an array, read-only.
 *
 * @param x The array to view.
 * @return const_array A read-only view of @p x without its axes of extent
 * one.
 * @throws std::invalid_argument If @p x is not initialized.
 */
REXLIB_API
const_array squeeze(const_array_ref x);

/**
 * @brief Remove the named axes, of extent one, from an array.
 *
 * @param x The array to view.
 * @param axes The axes to remove. Each must be in [-rank, rank), have an
 * extent of one and be named once.
 * @return array A view of @p x without the named axes.
 * @throws std::invalid_argument If @p x is not initialized, an axis is
 * named more than once or its extent is not one.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
array squeeze(array &x, span<const std::ptrdiff_t> axes);

/**
 * @brief Remove the named axes, of extent one, from an array, read-only.
 *
 * @param x The array to view.
 * @param axes The axes to remove. Each must be in [-rank, rank), have an
 * extent of one and be named once.
 * @return const_array A read-only view of @p x without the named axes.
 * @throws std::invalid_argument If @p x is not initialized, an axis is
 * named more than once or its extent is not one.
 * @throws std::out_of_range If an axis exceeds bounds.
 */
REXLIB_API
const_array squeeze(const_array_ref x, span<const std::ptrdiff_t> axes);

/**
 * @brief Insert an axis of extent one into an array.
 *
 * @param x The array to view.
 * @param axis The position of the new axis in the result. Must be in
 * [-(rank + 1), rank]; negative values count from the end of the result.
 * @return array A view of @p x with one more axis.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If @p axis exceeds bounds.
 */
REXLIB_API
array expand_dims(array &x, std::ptrdiff_t axis);

/**
 * @brief Insert an axis of extent one into an array, read-only.
 *
 * @param x The array to view.
 * @param axis The position of the new axis in the result. Must be in
 * [-(rank + 1), rank]; negative values count from the end of the result.
 * @return const_array A read-only view of @p x with one more axis.
 * @throws std::invalid_argument If @p x is not initialized.
 * @throws std::out_of_range If @p axis exceeds bounds.
 */
REXLIB_API
const_array expand_dims(const_array_ref x, std::ptrdiff_t axis);

/**
 * @brief View an array as broadcast to the given extents.
 *
 * Axes are matched from the end; missing leading axes and axes of extent
 * one are repeated with a stride of zero.
 *
 * @param x The array to view.
 * @param extents The extents of the result.
 * @return array A view of @p x with the requested extents.
 * @throws std::invalid_argument If @p x is not initialized or cannot be
 * broadcast to @p extents.
 *
 * @warning Several elements of the result may be the same element of
 * @p x, so an operation writing to the result writes to it more than once
 * in no defined order.
 */
REXLIB_API
array broadcast_to(array &x, span<const std::size_t> extents);

/**
 * @brief View an array as broadcast to the given extents, read-only.
 *
 * @param x The array to view.
 * @param extents The extents of the result.
 * @return const_array A read-only view of @p x with the requested extents.
 * @throws std::invalid_argument If @p x is not initialized or cannot be
 * broadcast to @p extents.
 */
REXLIB_API
const_array broadcast_to(const_array_ref x, span<const std::size_t> extents);

/**
 * @brief Give an array other extents, aliasing it when possible.
 *
 * The elements are taken and placed in row-major order. When the layout of
 * @p x allows it, the result is a view of @p x, as described in
 * @ref strided_layout::try_reshape. Otherwise it behaves like
 * @ref reshape_copy.
 *
 * @param x The array to reshape.
 * @param extents The extents of the result. They must describe as many
 * elements as @p x holds.
 * @param context The execution environment, used only when copying.
 * @return array The reshaped array.
 * @throws std::invalid_argument If @p x is not initialized or @p extents
 * describe a different number of elements.
 *
 * @warning The returned array may alias the input array. Thus modifications
 * to it may have side-effects on the input array and vice-versa. Prefer
 * @ref reshape_copy if this is a concern.
 */
REXLIB_API
array reshape(
	array &x,
	span<const std::size_t> extents,
	const execution_context &context
);

/**
 * @brief Give an array other extents, enforcing a copy.
 *
 * The elements are taken and placed in row-major order into fresh,
 * contiguous storage, so the result never aliases the input.
 *
 * @param x The array to reshape.
 * @param extents The extents of the result. They must describe as many
 * elements as @p x holds.
 * @param context The execution environment.
 * @param out Optional array to reuse. If provided, its resources may be
 * re-used and it will be overwritten with the newly created array.
 * @return array The reshaped array.
 * @throws std::invalid_argument If @p x is not initialized or @p extents
 * describe a different number of elements.
 */
REXLIB_API
array reshape_copy(
	const_array_ref x,
	span<const std::size_t> extents,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Collapse an array into a single axis, aliasing it when possible.
 *
 * Equivalent to @ref reshape with the element count as the only extent.
 *
 * @param x The array to flatten.
 * @param context The execution environment, used only when copying.
 * @return array The flattened array.
 * @throws std::invalid_argument If @p x is not initialized.
 *
 * @warning The returned array may alias the input array. Thus modifications
 * to it may have side-effects on the input array and vice-versa. Prefer
 * @ref flatten_copy if this is a concern.
 */
REXLIB_API
array flatten(array &x, const execution_context &context);

/**
 * @brief Collapse an array into a single axis, enforcing a copy.
 *
 * Equivalent to @ref reshape_copy with the element count as the only
 * extent.
 *
 * @param x The array to flatten.
 * @param context The execution environment.
 * @param out Optional array to reuse. If provided, its resources may be
 * re-used and it will be overwritten with the newly created array.
 * @return array The flattened array.
 * @throws std::invalid_argument If @p x is not initialized.
 */
REXLIB_API
array flatten_copy(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

} // namespace rexlib
