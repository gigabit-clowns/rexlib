// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief Divide two unsigned integers.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The quotient. It is never negative, so rounding it down is
 * what C does. Zero when the divisor is zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
floor_div(T x, T y);

/**
 * @brief Divide two signed integers, rounding towards negative infinity.
 *
 * C rounds a quotient towards zero, so -7 / 3 is -2 there. Rounding
 * towards negative infinity instead gives -3, which is what NumPy and
 * Python compute and what pairs with @ref floor_mod to satisfy
 * `floor_div(x, y) * y + floor_mod(x, y) == x` for either sign of a
 * divisor that is not zero.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The quotient, rounded down and wrapped to the element type: the
 * lowest integer divided by minus one is itself. Zero when the divisor is
 * zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_div(T x, T y);

/**
 * @brief Divide two floating point elements, rounding towards negative
 * infinity.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The quotient, rounded down to an integer value.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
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
REXLIB_PORTABLE_FUNCTION
T to_divisor_sign(T remainder, T divisor);

/**
 * @brief Take the remainder of the division of two unsigned integers.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The remainder, as C computes it. Zero when the divisor is zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
floor_mod(T x, T y);

/**
 * @brief Take the remainder of the division of two signed integers that
 * rounds towards negative infinity.
 *
 * The remainder takes the sign of the divisor rather than of the dividend,
 * so -7 % 3 is 2 rather than C's -1. This is what NumPy and Python compute,
 * and it is the remainder that pairs with @ref floor_div.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The remainder. Zero when the divisor is zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_mod(T x, T y);

/**
 * @brief Take the remainder of the division of two floating point elements
 * that rounds towards negative infinity.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The remainder, with the sign of the divisor.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!std::is_integral<T>::value, T>::type
floor_mod(T x, T y);

} // namespace portable
} // namespace rexlib

#include "floor_division.inl"
