// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "softmax_statistics.hpp"

#include <backends/cpu/skeletons/reduction/logsumexp_kernel.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduction kernel computing the statistics of a softmax.
 *
 * It accumulates as logsumexp_kernel does, and finalizes to the largest
 * element and the sum of the exponentials of all the elements relative to
 * it.
 *
 * When the largest element is not finite the sum is not a number.
 */
class softmax_reduction_kernel : public logsumexp_kernel
{
public:
	/**
	 * @brief Write the statistics of a block.
	 *
	 * @param statistics The statistics.
	 * @param largest The largest element accumulated.
	 * @param sum The sum accumulated, of the other elements.
	 * @param count The number of elements.
	 */
	template <typename Accumulator>
	void finalize(
		softmax_statistics *statistics,
		const Accumulator &largest,
		const double &sum,
		std::size_t count
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_reduction_kernel.inl"
