// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "softmax_statistics.hpp"

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel dividing the exponential of each element, relative to
 * the largest one of its block, by the divisor of the block.
 *
 * The largest element and the divisor are converted to the computation
 * type of the value, where the exponential and the division are made. The
 * result element may be the value element.
 */
class softmax_map_kernel
{
public:
	/**
	 * @brief Map a run.
	 *
	 * @param pointers The first result element, the first value and the
	 * statistics of the first value's block.
	 * @param strides The strides of the result, of the value and of the
	 * statistics, in elements.
	 * @param count The number of elements of the run.
	 */
	template <
		typename Out,
		typename In,
		typename OutStride,
		typename InStride,
		typename StatisticsStride
	>
	void operator()(
		const std::tuple<Out*, const In*, const softmax_statistics*> &pointers,
		const std::tuple<OutStride, InStride, StatisticsStride> &strides,
		std::size_t count
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_map_kernel.inl"
