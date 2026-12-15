// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Round the square root of an integer down.
 *
 * @tparam T The integer type.
 * @param value The integer. From 0 to two to the power of 62.
 * @return T The largest s with s s <= value.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
T floor_square_root(T value) noexcept;

} // namespace portable
} // namespace rexlib

#include "floor_square_root.inl"
