// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/reduction/logsumexp_kernel.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduction kernel computing what a softmax divides by.
 *
 * It accumulates as logsumexp_kernel does, and finalizes to two statistics:
 * the largest element, and the sum of the exponentials of all the elements
 * relative to it.
 *
 * When the largest element is not finite the sum is not a number.
 */
class softmax_reduction_kernel : public logsumexp_kernel
{
public:
	/**
	 * @brief Write the largest element and the sum of the exponentials
	 * relative to it.
	 *
	 * @param largest_result The largest element.
	 * @param divisor The sum of the exponentials.
	 * @param largest The largest element accumulated.
	 * @param sum The sum accumulated, of the other elements.
	 * @param count The number of elements.
	 */
	template <typename Accumulator>
	void finalize(
		double *largest_result,
		double *divisor,
		const Accumulator &largest,
		const double &sum,
		std::size_t count
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_reduction_kernel.inl"
