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
 * @brief How many of the elements folded into one output element are set.
 *
 * Computes what the `count_nonzero` operation computes for each output
 * element. A reducer as @ref sum_reducer describes them. An element enters
 * the count as one or as nothing, as @ref boolean_cast tests it; the
 * accumulator is the output's integer type.
 */
struct count_nonzero_reducer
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
	 * @return A One if the element is set, zero otherwise.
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
	 * @tparam A The accumulator type.
	 * @return A Zero.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A identity() const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "count_nonzero_reducer.inl"
