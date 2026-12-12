// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "arithmetic_reducer.hpp"

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The arithmetic of @ref sum_reducer, which adds two values.
 */
struct sum_arithmetic
{
	/**
	 * @brief Fold two values.
	 *
	 * @tparam T The type of the values.
	 * @param x The first value.
	 * @param y The second value.
	 * @return T Their sum, as @ref sum_of computes it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	static T combine(T x, T y) noexcept;

	/**
	 * @brief Get the value that leaves any value unchanged.
	 *
	 * @return int Zero.
	 */
	REXLIB_PORTABLE_FUNCTION
	static int neutral() noexcept;
};

/**
 * @brief The sum of the elements folded into one output element.
 *
 * Computes what the `sum` operation computes for each output element. A
 * reducer says how the elements of a reduction fold into one accumulator
 * and what the accumulator gives, and each backend decides the order:
 *
 * - `lift` makes the accumulator of one element. A fold starts from the
 *   lift of its first element, so that a reduction over one element gives
 *   that element as it is, `-0` included. A reducer that depends on where
 *   an element lies, as `argmin_reducer`, takes after the element its
 *   index as `std::int64_t`, in `lift` and in `accumulate`: its linear
 *   position along the reduced axes in row-major order, whatever order a
 *   backend visits the elements in.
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
 * The members are those of @ref arithmetic_reducer over addition, so the
 * type rule of the operation alone decides what a sum accumulates in.
 */
struct sum_reducer : arithmetic_reducer<sum_arithmetic>
{
};

} // namespace portable
} // namespace rexlib

#include "sum_reducer.inl"
