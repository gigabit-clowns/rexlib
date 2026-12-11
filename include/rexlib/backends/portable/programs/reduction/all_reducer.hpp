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
 * @brief Whether every element folded into one output element is set.
 *
 * Computes what the `all` operation computes for each output element.
 * A reducer as @ref sum_reducer describes them. The accumulator is the
 * boolean output; an element enters it as @ref boolean_cast tests it.
 */
struct all_reducer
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
	 * @return A Whether the element is set.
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
	 * @return A Whether both hold.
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
	 * @return A True: a conjunction of nothing holds of everything.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A identity() const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "all_reducer.inl"
