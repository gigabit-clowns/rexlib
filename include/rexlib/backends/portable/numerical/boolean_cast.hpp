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
 * @brief Read a real element as a truth value.
 *
 * An element is true when it differs from the zero of its own type.
 * Comparing against a typed zero avoids the conversion to bool that some
 * compilers warn about.
 *
 * @tparam T The element type.
 * @param value The element.
 * @return bool Whether the element is true.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!is_complex_value<T>::value, bool>::type
boolean_cast(const T &value) noexcept;

/**
 * @brief Read a complex element as a truth value.
 *
 * A complex number is false only when both of its parts are, since its
 * zero is the origin.
 *
 * @tparam T The element type.
 * @param value The element.
 * @return bool Whether the element is true.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<is_complex_value<T>::value, bool>::type
boolean_cast(const T &value) noexcept;

} // namespace portable
} // namespace rexlib

#include "boolean_cast.inl"
