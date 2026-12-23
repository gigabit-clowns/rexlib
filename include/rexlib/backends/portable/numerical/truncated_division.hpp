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
 * @return T The quotient, rounded towards zero. Zero when the divisor is
 * zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
truncated_div(T x, T y) noexcept;

/**
 * @brief Divide two signed integers, rounding towards zero.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The quotient, wrapped to the element type: the lowest integer
 * divided by minus one is itself. Zero when the divisor is zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
truncated_div(T x, T y) noexcept;

/**
 * @brief Take the remainder of the division of two unsigned integers.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The remainder. Zero when the divisor is zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
truncated_mod(T x, T y) noexcept;

/**
 * @brief Take the remainder of the division of two signed integers that
 * rounds towards zero.
 *
 * @tparam T The element type.
 * @param x The dividend.
 * @param y The divisor.
 * @return T The remainder, with the sign of the dividend. Zero when the
 * divisor is zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
truncated_mod(T x, T y) noexcept;

} // namespace portable
} // namespace rexlib

#include "truncated_division.inl"
