// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "softmax_statistics.hpp"

#include "../../annotations.hpp"
#include "../reduction/logsumexp_reducer.hpp"

#include <cstddef>

namespace rexlib
{
namespace portable
{

/**
 * @brief The statistics of a softmax of the elements of a block.
 *
 * Folds as @ref logsumexp_reducer does, whose accumulator, `lift`,
 * `accumulate`, `merge` and `identity` it takes, and finalizes to the
 * largest element and the divisor instead of a logarithm.
 */
struct softmax_statistics_reducer
	: logsumexp_reducer
{
	/**
	 * @brief Give the statistics from the accumulator of every element.
	 *
	 * @tparam A The accumulator type.
	 * @param accumulator The largest element accumulated and the sum of
	 * the exponentials of the others relative to it.
	 * @param count The number of elements. Not read.
	 * @return softmax_statistics<typename A::value_type> The largest
	 * element and one plus the sum, rounded to the type of the largest
	 * element; a NaN divisor when the largest element is not finite.
	 */
	template <typename A>
	REXLIB_PORTABLE_FUNCTION
	softmax_statistics<typename A::value_type> finalize(
		A accumulator,
		std::size_t count
	) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "softmax_statistics_reducer.inl"
