// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../annotations.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief The larger of two elements, an unordered one winning.
 *
 * std::max and std::fmax both answer for a not-a-number, and neither
 * answers the way NumPy does. std::max returns whichever operand the
 * comparison happens to favour, so it propagates a not-a-number from one
 * side and swallows it from the other; std::fmax deliberately quiets it
 * and returns the other operand. NumPy propagates it from either side,
 * which is the only answer that keeps the operation commutative, and is
 * what this gives.
 *
 * @tparam T The element type, a floating point one.
 * @param x The first element.
 * @param y The second element.
 * @return T The larger, or whichever is not a number.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<std::is_floating_point<T>::value, T>::type
maximum_of(T x, T y) noexcept;

/**
 * @brief The larger of two elements that cannot be unordered.
 *
 * @tparam T The element type, one that cannot hold a not-a-number.
 * @param x The first element.
 * @param y The second element.
 * @return T The larger.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!std::is_floating_point<T>::value, T>::type
maximum_of(T x, T y) noexcept;

/**
 * @brief The larger of two booleans.
 *
 * @param x The first boolean.
 * @param y The second boolean.
 * @return bool The disjunction of both.
 */
REXLIB_PORTABLE_FUNCTION
bool maximum_of(bool x, bool y) noexcept;

/**
 * @brief The smaller of two elements, an unordered one winning.
 *
 * @see maximum_of
 *
 * @tparam T The element type, a floating point one.
 * @param x The first element.
 * @param y The second element.
 * @return T The smaller, or whichever is not a number.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<std::is_floating_point<T>::value, T>::type
minimum_of(T x, T y) noexcept;

/**
 * @brief The smaller of two elements that cannot be unordered.
 *
 * @tparam T The element type, one that cannot hold a not-a-number.
 * @param x The first element.
 * @param y The second element.
 * @return T The smaller.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!std::is_floating_point<T>::value, T>::type
minimum_of(T x, T y) noexcept;

/**
 * @brief The smaller of two booleans.
 *
 * @param x The first boolean.
 * @param y The second boolean.
 * @return bool The conjunction of both.
 */
REXLIB_PORTABLE_FUNCTION
bool minimum_of(bool x, bool y) noexcept;

/**
 * @brief Whether an element should displace the current largest.
 *
 * The comparison behind @ref maximum_of, answering with which of the two won
 * rather than with the winner itself, which is what an operation reporting a
 * position needs. Strict, so that an equal element does not displace the one
 * already held and a tie keeps the first place it was seen.
 *
 * A not-a-number displaces any number and nothing displaces it, so the first
 * one encountered is the one reported. That is what NumPy's argmax answers,
 * and it is the same rule @ref maximum_of follows.
 *
 * @tparam T The element type, a floating point one.
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool True if @p x should displace @p y.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<std::is_floating_point<T>::value, bool>::type
exceeds(T x, T y) noexcept;

/**
 * @brief Whether an element that cannot be unordered should displace the
 * current largest.
 *
 * @tparam T The element type, one that cannot hold a not-a-number.
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool True if @p x is greater than @p y.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
exceeds(T x, T y) noexcept;

/**
 * @brief Whether a boolean should displace the current largest.
 *
 * Spelled as a conjunction rather than a comparison, which is the only way a
 * boolean holds the answer and what keeps the comparison warning-free.
 *
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool True if @p x is set and @p y is not.
 */
REXLIB_PORTABLE_FUNCTION
bool exceeds(bool x, bool y) noexcept;

/**
 * @brief Whether an element should displace the current smallest.
 *
 * The counterpart of @ref exceeds for the smallest element: strict, and
 * with a not-a-number displacing any number while nothing displaces it.
 *
 * @tparam T The element type, a floating point one.
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool True if @p x should displace @p y.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<std::is_floating_point<T>::value, bool>::type
precedes(T x, T y) noexcept;

/**
 * @brief Whether an element that cannot be unordered should displace the
 * current smallest.
 *
 * @tparam T The element type, one that cannot hold a not-a-number.
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool True if @p x is less than @p y.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
precedes(T x, T y) noexcept;

/**
 * @brief Whether a boolean should displace the current smallest.
 *
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool True if @p x is not set and @p y is.
 */
REXLIB_PORTABLE_FUNCTION
bool precedes(bool x, bool y) noexcept;

} // namespace portable
} // namespace rexlib

#include "ordering.inl"
