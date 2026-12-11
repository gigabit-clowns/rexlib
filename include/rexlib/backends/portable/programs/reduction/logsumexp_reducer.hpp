// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <cstddef>

namespace rexlib
{
namespace portable
{

/**
 * @brief The accumulator of a logarithm of a sum of exponentials.
 *
 * @tparam T The type the input is computed in.
 */
template <typename T>
struct logsumexp_accumulator
{
	/// The type the input is computed in, and the output.
	using value_type = T;

	/// The largest element met.
	T largest;

	/// The sum of the exponentials of the other elements, relative to the
	/// largest one.
	double sum;
};

/**
 * @brief The logarithm of the sum of the exponentials of the elements
 * folded into one output element.
 *
 * Computes what the `logsumexp` operation computes for each output element.
 * The accumulator holds the largest element met, in the type the input is
 * computed in, and the sum of the exponentials of the other elements
 * relative to it, in double whatever that type is. The result is the
 * largest element plus the `log1p` of the sum, both in that type: a
 * `log1p` in double would cost a device whose double precision is slow
 * more than the whole fold of a short line. No exponent is positive, so no
 * exponential overflows.
 *
 * - An element below the largest one adds its exponential, taken in the
 *   type the input is computed in (`accumulate`).
 * - An element above it, or a merge, rescales the smaller side to the
 *   larger with an exponential taken in double.
 * - An element equal to the largest one adds 1 and takes no exponential.
 * - A NaN makes the sum a NaN, whatever the order.
 *
 * The identity is -inf with a sum of -1: it finalizes to -inf, and merging
 * it into another accumulator leaves that one as it was.
 */
struct logsumexp_reducer
{
	/**
	 * @brief The type of the accumulator.
	 *
	 * @tparam Output The type the output is computed in. Not read: it is
	 * the input's.
	 * @tparam Input The type the input is computed in.
	 */
	template <typename Output, typename Input>
	using accumulator_type = logsumexp_accumulator<Input>;

	/**
	 * @brief Make the accumulator of one element.
	 *
	 * @tparam A The accumulator type.
	 * @tparam T The type the element is computed in.
	 * @param value The element.
	 * @return A The element as the largest, with nothing else summed.
	 */
	template <typename A, typename T>
	REXLIB_PORTABLE_FUNCTION
	A lift(T value) const noexcept;

	/**
	 * @brief Fold one element into an accumulator.
	 *
	 * @tparam A The accumulator type.
	 * @tparam T The type the element is computed in.
	 * @param accumulator The accumulator of the elements before.
	 * @param value The element.
	 * @return A The accumulator of those elements and this one, whose
	 * exponential is taken in the type of the largest element when it is
	 * below it.
	 */
	template <typename A, typename T>
	REXLIB_PORTABLE_FUNCTION
	A accumulate(A accumulator, T value) const noexcept;

	/**
	 * @brief Fold two accumulators into one.
	 *
	 * @tparam A The accumulator type.
	 * @param accumulator The accumulator of the elements before.
	 * @param other The accumulator of the elements after.
	 * @return A The accumulator of all of them, relative to the larger of
	 * their largest elements.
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
	 * @return typename A::value_type The largest element plus the `log1p`
	 * of the sum, computed in the type of the largest element.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	typename A::value_type finalize(
		A accumulator,
		std::size_t count
	) const noexcept;

	/**
	 * @brief Get the accumulator of no elements.
	 *
	 * @tparam A The accumulator type.
	 * @return A -inf, with a sum of -1.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	A identity() const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "logsumexp_reducer.inl"
