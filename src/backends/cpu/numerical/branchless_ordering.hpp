// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Whether an element should displace the current largest, answered
 * without a branch.
 *
 * It answers as portable::exceeds does. Every comparison is made whatever
 * the operands are, so a loop that tests many elements can test several at
 * once. portable::exceeds is the one for a loop that seldom displaces the
 * element it holds and carries it from one test to the next.
 *
 * This form is the CPU's own. It is made of std::isgreater, which a device
 * does not have: in a CUDA kernel it compiles and answers false for every
 * pair.
 *
 * @tparam T The element type, a floating point one.
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool True if @p x should displace @p y.
 */
template <typename T>
typename std::enable_if<std::is_floating_point<T>::value, bool>::type
exceeds_branchless(T x, T y) noexcept;

/**
 * @brief Whether an element that cannot be unordered should displace the
 * current largest, answered without a branch.
 *
 * @tparam T The element type, one that cannot hold a not-a-number.
 * @param x The candidate element.
 * @param y The element currently held.
 * @return bool What portable::exceeds answers, which has no branch for
 * such a type.
 */
template <typename T>
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
exceeds_branchless(T x, T y) noexcept;

} // namespace cpu
} // namespace rexlib

#include "branchless_ordering.inl"
