// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <complex>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Get the sign of a boolean.
 *
 * @param value The boolean.
 * @return bool The boolean itself: true is positive and false is zero.
 */
bool sign_of(bool value) noexcept;

/**
 * @brief Get the sign of an element.
 *
 * @tparam T The element type.
 * @param value The element.
 * @return T One for a positive element, minus one for a negative one and
 * zero for zero. A not-a-number is returned as it is.
 */
template <typename T>
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
sign_of(T value) noexcept;

template <typename T>
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
sign_of(T value) noexcept;

template <typename T>
typename std::enable_if<std::is_floating_point<T>::value, T>::type
sign_of(T value) noexcept;

/**
 * @brief Get the sign of a complex element.
 *
 * @tparam T The type of the parts.
 * @param value The element.
 * @return std::complex<T> The element divided by its magnitude, or the
 * element itself when its magnitude is zero.
 */
template <typename T>
std::complex<T> sign_of(const std::complex<T> &value) noexcept;

} // namespace cpu
} // namespace rexlib

#include "sign.inl"
