// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief Get the position along a line of n elements that an index names.
 *
 * An index i below zero counts from the end of the line, as i + n. An
 * index that is still outside [0, n) names the nearest end of the line.
 * So every index names a position, and none is out of range:
 *
 *     clamp(i < 0 ? i + n : i, 0, n - 1)
 *
 * No step overflows, since n is at least one.
 *
 * @param index The index i.
 * @param extent The number n of elements of the line, at least one.
 * @return std::int64_t The position, in [0, n).
 * @see ops::take_along_axis_operation
 * @see ops::add_along_axis_operation
 */
REXLIB_PORTABLE_FUNCTION
std::int64_t along_axis_position(
	std::int64_t index,
	std::int64_t extent
) noexcept;

} // namespace portable
} // namespace rexlib

#include "along_axis_position.inl"
