// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <complex>

namespace rexlib
{
namespace cpu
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
T sum_of(T x, T y) noexcept;

/**
 * @brief Add two booleans.
 *
 * @param x The first addend.
 * @param y The second addend.
 * @return bool The disjunction of both, the only sum a boolean holds.
 */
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
T difference_of(T x, T y) noexcept;

/**
 * @brief Subtract a boolean from another.
 *
 * @param x The minuend.
 * @param y The subtrahend.
 * @return bool The exclusive disjunction of both.
 */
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
T product_of(T x, T y) noexcept;

/**
 * @brief Multiply two booleans.
 *
 * @param x The first factor.
 * @param y The second factor.
 * @return bool The conjunction of both.
 */
bool product_of(bool x, bool y) noexcept;

/**
 * @brief Multiply the conjugate of an element by another element.
 *
 * @tparam T The element type.
 * @param x The factor to conjugate. A real element is its own conjugate.
 * @param y The other factor.
 * @return T The product.
 */
template <typename T>
T conjugated_product_of(T x, T y) noexcept;

template <typename T>
std::complex<T> conjugated_product_of(
	const std::complex<T> &x,
	const std::complex<T> &y
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "arithmetic.inl"
