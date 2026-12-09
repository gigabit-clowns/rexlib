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
