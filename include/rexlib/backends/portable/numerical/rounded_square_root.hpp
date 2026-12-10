// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Round the square root of an integer to the nearest integer.
 *
 * The square root of an integer is never halfway between two integers, so
 * the result is exact: it is the s with s (s - 1) < value <= s (s + 1).
 *
 * @tparam T The integer type.
 * @param value The integer. From 0 to two to the power of 62.
 * @return T The integer nearest to the square root.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
T rounded_square_root(T value) noexcept;

} // namespace portable
} // namespace rexlib

#include "rounded_square_root.inl"
