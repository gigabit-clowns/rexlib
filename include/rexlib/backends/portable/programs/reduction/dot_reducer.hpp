// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "arithmetic_reducer.hpp"
#include "sum_reducer.hpp"

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The sum of the products of two operands folded into one output
 * element, neither conjugated.
 *
 * Computes what the `matmul` and `matvec` operations compute for each
 * output element, as a contraction of their cores. A reducer as
 * @ref sum_reducer describes them, whose accumulator is made from a pair
 * of elements, one of each input: their product. The other members are
 * those of @ref sum_reducer, so the products are added as @ref sum_of
 * adds, wrapping for integers.
 *
 * @see vecdot_reducer, which conjugates the first element.
 */
struct dot_reducer : arithmetic_reducer<sum_arithmetic>
{
	/**
	 * @brief Make the accumulator of one pair of elements.
	 *
	 * Hides the `lift` of one element, which this reducer does not have.
	 *
	 * @tparam A The accumulator type.
	 * @tparam T The type the elements are computed in.
	 * @param x The element of the first input.
	 * @param y The element of the second input.
	 * @return A Their product, as @ref product_of computes it in the
	 * accumulator type.
	 */
	template <typename A, typename T>
	REXLIB_PORTABLE_FUNCTION
	A lift(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "dot_reducer.inl"
