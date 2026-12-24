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
 * @brief Convert an integer to the type its arithmetic wraps in.
 *
 * The sum, the difference and the product of two signed integers are
 * undefined when they do not fit their promoted type, and so is the product
 * of two unsigned integers that promote to a signed one. In the unsigned
 * type of the promotion the three are defined for every value, and
 * converted back to the element type they are the result wrapped to it.
 *
 * @tparam T The element type, an integer.
 * @param x The element.
 * @return The element in the unsigned type of its promotion.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::make_unsigned<
	typename std::enable_if<std::is_integral<T>::value, decltype(+T())>::type
>::type
to_wrapping(T x) noexcept;

/**
 * @brief Convert an element that is not an integer to the type its
 * arithmetic is computed in.
 *
 * @tparam T The element type.
 * @param x The element.
 * @return T The element itself.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!std::is_integral<T>::value, T>::type
to_wrapping(const T &x) noexcept;

/**
 * @brief Add two elements.
 *
 * @tparam T The element type.
 * @param x The first addend.
 * @param y The second addend.
 * @return T The sum, wrapped to the element type.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
T sum_of(T x, T y) noexcept;

/**
 * @brief Add two booleans.
 *
 * @param x The first addend.
 * @param y The second addend.
 * @return bool The disjunction of both, the only sum a boolean holds.
 */
REXLIB_PORTABLE_FUNCTION
bool sum_of(bool x, bool y) noexcept;

/**
 * @brief Subtract an element from another.
 *
 * @tparam T The element type.
 * @param x The minuend.
 * @param y The subtrahend.
 * @return T The difference, wrapped to the element type.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
T difference_of(T x, T y) noexcept;

/**
 * @brief Subtract a boolean from another.
 *
 * @param x The minuend.
 * @param y The subtrahend.
 * @return bool The exclusive disjunction of both.
 */
REXLIB_PORTABLE_FUNCTION
bool difference_of(bool x, bool y) noexcept;

/**
 * @brief Multiply two elements.
 *
 * @tparam T The element type.
 * @param x The first factor.
 * @param y The second factor.
 * @return T The product, wrapped to the element type.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
T product_of(T x, T y) noexcept;

/**
 * @brief Multiply two booleans.
 *
 * @param x The first factor.
 * @param y The second factor.
 * @return bool The conjunction of both.
 */
REXLIB_PORTABLE_FUNCTION
bool product_of(bool x, bool y) noexcept;

/**
 * @brief Multiply a complex element by a real one.
 *
 * @tparam T The complex type.
 * @param x The complex factor.
 * @param y The real factor.
 * @return T The product: each part of the complex factor times the real one.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<is_complex_value<T>::value, T>::type
product_of(const T &x, const typename T::value_type &y) noexcept;

/**
 * @brief Multiply the conjugate of a real element by another element.
 *
 * @tparam T The element type.
 * @param x The factor to conjugate. A real element is its own conjugate.
 * @param y The other factor.
 * @return T The product, as @ref product_of multiplies them.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!is_complex_value<T>::value, T>::type
conjugated_product_of(T x, T y) noexcept;

/**
 * @brief Multiply the conjugate of a complex element by another element.
 *
 * @tparam T The element type.
 * @param x The factor to conjugate.
 * @param y The other factor.
 * @return T The product.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<is_complex_value<T>::value, T>::type
conjugated_product_of(const T &x, const T &y) noexcept;

} // namespace portable
} // namespace rexlib

#include "arithmetic.inl"
