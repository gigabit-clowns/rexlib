// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"
#include "is_complex_value.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief Get the sign of a boolean.
 *
 * @param value The boolean.
 * @return bool The boolean itself: true is positive and false is zero.
 */
REXLIB_PORTABLE_FUNCTION
bool sign_of(bool value) noexcept;

/**
 * @brief Get the sign of an unsigned integer.
 *
 * @tparam T The element type.
 * @param value The element.
 * @return T One for a positive element and zero for zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
sign_of(T value) noexcept;

/**
 * @brief Get the sign of a signed integer.
 *
 * @tparam T The element type.
 * @param value The element.
 * @return T One for a positive element, minus one for a negative one and
 * zero for zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
sign_of(T value) noexcept;

/**
 * @brief Get the sign of a floating point element.
 *
 * @tparam T The element type.
 * @param value The element.
 * @return T One for a positive element, minus one for a negative one and
 * zero for zero. A not-a-number is returned as it is.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<std::is_floating_point<T>::value, T>::type
sign_of(T value) noexcept;

/**
 * @brief Get the sign of a complex element.
 *
 * @tparam T The element type.
 * @param value The element.
 * @return T The element divided by its magnitude, or the element itself
 * when its magnitude is zero.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<is_complex_value<T>::value, T>::type
sign_of(const T &value) noexcept;

} // namespace portable
} // namespace rexlib

#include "sign.inl"
