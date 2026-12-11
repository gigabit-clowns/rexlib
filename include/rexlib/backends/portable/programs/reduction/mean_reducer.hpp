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
 * @brief The average of the elements folded into one output element.
 *
 * Computes what the `mean` operation computes for each output element.
 * A reducer as @ref sum_reducer describes them. The accumulator is the type
 * the output is computed in, the inexact counterpart of the input's type,
 * so an integer array averages in double. It sums as @ref sum_reducer does
 * and divides once, by the count, when it finalizes.
 */
struct mean_reducer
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
	 * @return A The element, converted.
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
	 * @return A Their sum, as @ref sum_of adds them.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A merge(A accumulator, A other) const noexcept;


	/**
	 * @brief Give the average from the sum of every element.
	 *
	 * @tparam A The accumulator type, not complex.
	 * @param accumulator The sum of the elements.
	 * @param count The number of elements.
	 * @return A The sum divided by the count: NaN for no elements.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<A>::value, A>::type
	finalize(A accumulator, std::size_t count) const noexcept;

	/**
	 * @brief Give the average from the sum of every element.
	 *
	 * @tparam A The accumulator type, complex.
	 * @param accumulator The sum of the elements.
	 * @param count The number of elements.
	 * @return A Each part of the sum divided by the count, so that each
	 * part is rounded once (rule 5).
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<A>::value, A>::type
	finalize(A accumulator, std::size_t count) const noexcept;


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

#include "mean_reducer.inl"
