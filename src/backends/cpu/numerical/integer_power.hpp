// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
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
T integer_power(T base, T exponent) noexcept;

} // namespace cpu
} // namespace rexlib

#include "integer_power.inl"
