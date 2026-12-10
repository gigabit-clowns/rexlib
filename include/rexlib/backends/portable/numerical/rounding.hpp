// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Round an element to the nearest integer, halves going to the even
 * one.
 *
 * The result does not depend on the floating point rounding mode.
 *
 * @tparam T The floating point element type.
 * @param value The value to round.
 * @return T The nearest integer. An infinity or a not-a-number is returned
 * as it is.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
T round_half_to_even(T value) noexcept;

} // namespace portable
} // namespace rexlib

#include "rounding.inl"
