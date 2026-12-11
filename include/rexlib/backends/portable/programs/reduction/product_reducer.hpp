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
 * @brief The product of the elements folded into one output element.
 *
 * Computes what the `product` operation computes for each output element.
 * A reducer as @ref sum_reducer describes them. The accumulator is the type
 * the output is computed in, so the type rule of the operation alone
 * decides what a product accumulates in.
 */
struct product_reducer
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
	 * @return A Their product, as @ref product_of multiplies them.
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
	 * @return A One.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<A>::value, A>::type
	identity() const noexcept;

	/**
	 * @brief Get the accumulator of no elements.
	 *
	 * @tparam A The accumulator type, complex.
	 * @return A One, made from a part of one and a part of zero.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<A>::value, A>::type
	identity() const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "product_reducer.inl"
