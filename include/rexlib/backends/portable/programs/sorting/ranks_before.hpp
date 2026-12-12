// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief Tell whether an element of a line ranks before another in a
 * selection.
 *
 * An element ranks before another when the order puts its value first, or
 * when the order puts neither value first and its position along the line
 * is the smaller one. No two elements of a line have the same position, so
 * of any two one ranks before the other: the elements of a line are in a
 * strict total order, and the elements a selection keeps, and their order,
 * do not depend on how they were compared.
 *
 * The arguments are taken by reference, so that a caller that holds an
 * element in memory passes it there and its position is read only when the
 * values tie: by value, a CPU heap took 13% more instructions.
 *
 * @tparam Order The order of the selection, invoked as order(x, y) with two
 * values. It tells whether x goes before y, and it does not for two equal
 * values.
 * @tparam T The type the values are computed in.
 * @param order The order.
 * @param x The value of the first element.
 * @param x_position The position of the first element along the line.
 * @param y The value of the second element.
 * @param y_position The position of the second element along the line.
 * @return bool Whether the first element ranks before the second.
 */
template <typename Order, typename T>
REXLIB_PORTABLE_FUNCTION
bool ranks_before(
	const Order &order,
	const T &x,
	const std::int64_t &x_position,
	const T &y,
	const std::int64_t &y_position
) noexcept;

} // namespace portable
} // namespace rexlib

#include "ranks_before.inl"
