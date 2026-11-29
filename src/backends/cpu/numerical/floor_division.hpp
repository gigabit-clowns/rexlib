// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Division that rounds towards negative infinity.
 *
 * C rounds a quotient towards zero, so -7 / 3 is -2 there. Rounding
 * towards negative infinity instead gives -3, which is what NumPy and
 * Python compute and what pairs with @ref floor_mod to satisfy
 * `floor_div(x, y) * y + floor_mod(x, y) == x` for either sign.
 *
 * @tparam T The element type. Unsigned types need no correction, their
 * quotient never being negative.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The quotient, rounded down.
 */
template <typename T>
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
floor_div(T x, T y);

template <typename T>
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_div(T x, T y);

template <typename T>
typename std::enable_if<!std::is_integral<T>::value, T>::type
floor_div(T x, T y);

/**
 * @brief Give a remainder the sign of the divisor.
 *
 * @tparam T The element type.
 * @param remainder The remainder as C computes it.
 * @param divisor The divisor whose sign it must take.
 * @return T The corrected remainder.
 */
template <typename T>
T to_divisor_sign(T remainder, T divisor);

/**
 * @brief Remainder of a division that rounds towards negative infinity.
 *
 * Takes the sign of the divisor rather than of the dividend, so -7 % 3 is
 * 2 rather than C's -1. This is what NumPy and Python compute, and it is
 * the remainder that pairs with @ref floor_div.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The remainder.
 */
template <typename T>
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
floor_mod(T x, T y);

template <typename T>
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_mod(T x, T y);

template <typename T>
typename std::enable_if<!std::is_integral<T>::value, T>::type
floor_mod(T x, T y);

} // namespace cpu
} // namespace rexlib

#include "floor_division.inl"
