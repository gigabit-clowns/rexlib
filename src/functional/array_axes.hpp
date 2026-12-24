// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>

#include <cstddef>

namespace rexlib
{

/**
 * @brief Get the number of axes of an array.
 *
 * @param x The array.
 * @return std::size_t The rank.
 */
std::size_t get_rank(const const_array_ref &x);

/**
 * @brief Resolve the axes a caller names against the rank of an array.
 *
 * Negative axes count from the end.
 *
 * @param x The array.
 * @param axes The axes named.
 * @return ops::axis_list The axes, each in [0, rank).
 * @throws std::out_of_range When an axis lies outside [-rank, rank).
 */
ops::axis_list resolve_axes(
	const const_array_ref &x,
	span<const std::ptrdiff_t> axes
);

/**
 * @brief Resolve the axis a caller names against two arrays that broadcast.
 *
 * The axis is resolved against the larger of the two ranks, the rank of
 * the broadcast result. Negative axes count from the end.
 *
 * @param x The first array.
 * @param y The second array.
 * @param axis The axis named.
 * @return std::size_t The axis, in [0, rank).
 * @throws std::out_of_range When the axis lies outside [-rank, rank).
 */
std::size_t resolve_broadcast_axis(
	const const_array_ref &x,
	const const_array_ref &y,
	std::ptrdiff_t axis
);

/**
 * @brief Resolve the axis a caller names against three arrays that
 * broadcast.
 *
 * The axis is resolved against the largest of the three ranks, the rank of
 * the broadcast result. Negative axes count from the end.
 *
 * @param x The first array.
 * @param y The second array.
 * @param z The third array.
 * @param axis The axis named.
 * @return std::size_t The axis, in [0, rank).
 * @throws std::out_of_range When the axis lies outside [-rank, rank).
 */
std::size_t resolve_broadcast_axis(
	const const_array_ref &x,
	const const_array_ref &y,
	const const_array_ref &z,
	std::ptrdiff_t axis
);

/**
 * @brief Name the last axes of an array, in order.
 *
 * @param x The array.
 * @param count The number of axes named.
 * @return ops::axis_list The axes rank - count to rank - 1.
 * @throws std::invalid_argument When the array has fewer than @p count
 * axes.
 */
ops::axis_list last_axes(const const_array_ref &x, std::size_t count);

/**
 * @brief Name every axis of an array, in order.
 *
 * @param x The array.
 * @return ops::axis_list The axes 0 to rank - 1.
 */
ops::axis_list every_axis(const const_array_ref &x);

} // namespace rexlib
