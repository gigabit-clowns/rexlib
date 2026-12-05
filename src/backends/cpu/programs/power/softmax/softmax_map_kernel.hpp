// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel dividing the exponential of each element, relative to
 * the largest one, by a divisor.
 *
 * The largest element and the divisor are converted to the computation
 * type of the value, where the exponential and the division are made. The
 * result element may be the value element.
 */
class softmax_map_kernel
{
public:
	/**
	 * @brief Construct the map of one batch element.
	 *
	 * @param largest The largest element.
	 * @param divisor The sum of the exponentials of the elements relative
	 * to the largest one.
	 */
	softmax_map_kernel(double largest, double divisor) noexcept;

	/**
	 * @brief Map a run.
	 *
	 * @param pointers The first result element and the first value of the
	 * run.
	 * @param strides The strides of the result and of the value, in
	 * elements.
	 * @param count The number of elements of the run.
	 */
	template <typename Out, typename In, typename OutStride, typename InStride>
	void operator()(
		const std::tuple<Out*, const In*> &pointers,
		const std::tuple<OutStride, InStride> &strides,
		std::size_t count
	) const noexcept;

private:
	double m_largest;
	double m_divisor;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_map_kernel.inl"
