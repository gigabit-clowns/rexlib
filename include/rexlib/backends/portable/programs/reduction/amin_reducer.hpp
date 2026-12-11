// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <cstddef>
#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief The smallest of the elements folded into one output element.
 *
 * Computes what the `amin` operation computes for each output element.
 * A reducer as @ref sum_reducer describes them. A NaN wins over any
 * other value, and `-0` is smaller than `+0`, as in IEEE 754-2019's
 * `minimum`, so the merge gives the same value in any order. Which of
 * several NaNs it gives does depend on the order.
 *
 * No identity, deliberately: an empty reduction has no smallest element,
 * and the shape rule of the operation rejects one, as NumPy does.
 */
struct amin_reducer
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
	 * @tparam A The accumulator type, not floating point.
	 * @param accumulator The accumulator of the elements before.
	 * @param other The accumulator of the elements after.
	 * @return A The smaller, as @ref minimum_of orders them.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!std::is_floating_point<A>::value, A>::type
	merge(A accumulator, A other) const noexcept;

	/**
	 * @brief Fold two accumulators into one.
	 *
	 * @tparam A The accumulator type, floating point.
	 * @param accumulator The accumulator of the elements before.
	 * @param other The accumulator of the elements after.
	 * @return A A NaN if either is one, `-0` for two zeros of opposite signs, and
	 * otherwise the smaller.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<std::is_floating_point<A>::value, A>::type
	merge(A accumulator, A other) const noexcept;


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

};

} // namespace portable
} // namespace rexlib

#include "amin_reducer.inl"
