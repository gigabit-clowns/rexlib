// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Raise an integer to an integer power.
 *
 * The power is computed by squaring and wraps to the element type: it is
 * the power modulo two to the number of bits of the type.
 *
 * @tparam T The integer element type.
 * @param base The base.
 * @param exponent The exponent.
 * @return T The power. With a negative exponent, the power truncated
 * towards zero: one for a base of one, plus or minus one for a base of
 * minus one, and zero for every other base.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
T integer_power(T base, T exponent) noexcept;

} // namespace portable
} // namespace rexlib

#include "integer_power.inl"
