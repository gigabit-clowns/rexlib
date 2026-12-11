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
 * @brief The sum of the elements folded into one output element.
 *
 * Computes what the `sum` operation computes for each output element. A
 * reducer says how the elements of a reduction fold into one accumulator
 * and what the accumulator gives, and each backend decides the order:
 *
 * - `lift` makes the accumulator of one element. A fold starts from the
 *   lift of its first element, so that a reduction over one element gives
 *   that element as it is, `-0` included.
 * - `merge` folds two accumulators, each of some of the elements, into the
 *   accumulator of all of them. It is associative and commutative,
 *   exactly for integers and up to rounding for floating point values,
 *   and up to which of several NaNs it gives, so a backend may fold the
 *   elements in any grouping and any order.
 * - `finalize` gives the value of the output from the accumulator of all
 *   the elements and their count.
 * - `identity` is the accumulator of no elements, which only a reduction
 *   over no elements uses.
 *
 * The accumulator of the sum is the type the output is computed in, so the
 * type rule of the operation alone decides what a sum accumulates in.
 */
struct sum_reducer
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
	 * @tparam T The type the element is computed in, the accumulator type.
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
	 * @param accumulator The sum of the elements before.
	 * @param other The sum of the elements after.
	 * @return A Their sum, as @ref sum_of adds them.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A merge(A accumulator, A other) const noexcept;

	/**
	 * @brief Give the output from the accumulator of every element.
	 *
	 * @tparam A The accumulator type.
	 * @param accumulator The sum of the elements.
	 * @param count The number of elements. Not read.
	 * @return A The sum.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A finalize(A accumulator, std::size_t count) const noexcept;

	/**
	 * @brief Get the accumulator of no elements.
	 *
	 * @tparam A The accumulator type, not complex.
	 * @return A Zero.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<A>::value, A>::type
	identity() const noexcept;

	/**
	 * @brief Get the accumulator of no elements.
	 *
	 * @tparam A The accumulator type, complex.
	 * @return A Zero, made from two zero parts.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<A>::value, A>::type
	identity() const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "sum_reducer.inl"
