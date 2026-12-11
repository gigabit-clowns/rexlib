// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"
#include "../../numerical/is_complex_value.hpp"

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief The reducer of an arithmetic operation folded over the elements.
 *
 * A reducer as @ref sum_reducer describes them, for the reductions that
 * fold their elements with one associative and commutative arithmetic
 * operation and give what it folds to, such as `sum` and `product`. The
 * accumulator is the type the output is computed in, so the type rule of
 * the operation alone decides what such a reduction accumulates in.
 *
 * @tparam Arithmetic The operation, a `struct` with a static
 * `combine(x, y)` that folds two values of any type the reduction admits
 * and a static `neutral()` that gives the `int` that `combine` leaves any
 * value unchanged with.
 */
template <typename Arithmetic>
struct arithmetic_reducer
{
	/**
	 * @brief The type of the accumulator.
	 *
	 * @tparam Output The type the output is computed in.
	 * @tparam Input The type the input is computed in.
	 */
	template <typename Output, typename Input>
	using accumulator_type = Output;

	/**
	 * @brief Make the accumulator of one element.
	 *
	 * @tparam A The accumulator type.
	 * @tparam T The type the element is computed in.
	 * @param value The element.
	 * @return A The element.
	 */
	template <typename A, typename T>
	REXLIB_PORTABLE_FUNCTION
	A lift(T value) const noexcept;

	/**
	 * @brief Fold two accumulators into one.
	 *
	 * @tparam A The accumulator type.
	 * @param accumulator The accumulator of the elements before.
	 * @param other The accumulator of the elements after.
	 * @return A What `Arithmetic::combine` folds them to.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A merge(A accumulator, A other) const noexcept;

	/**
	 * @brief Give the output from the accumulator of every element.
	 *
	 * @tparam A The accumulator type.
	 * @param accumulator The accumulator of the elements.
	 * @param count The number of elements. Not read.
	 * @return A The accumulator.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A finalize(A accumulator, std::size_t count) const noexcept;

	/**
	 * @brief Get the accumulator of no elements.
	 *
	 * @tparam A The accumulator type, not complex.
	 * @return A The neutral value of `Arithmetic`.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<A>::value, A>::type
	identity() const noexcept;

	/**
	 * @brief Get the accumulator of no elements.
	 *
	 * @tparam A The accumulator type, complex.
	 * @return A The neutral value of `Arithmetic`, made from that value as
	 * the real part and zero as the imaginary part.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<A>::value, A>::type
	identity() const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "arithmetic_reducer.inl"
