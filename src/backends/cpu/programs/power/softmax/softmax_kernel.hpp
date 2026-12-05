// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "softmax_map_kernel.hpp"
#include "softmax_reduction_kernel.hpp"

#include <backends/cpu/loops/reduction_element_adaptor.hpp>

#include <rexlib/core/platform/constexpr.hpp>

#include <array>
#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduce-map kernel of a softmax.
 *
 * The reduction computes the largest element of a batch element and the
 * sum of the exponentials of its elements relative to it. The map divides
 * the exponential of each element, relative to the largest one, by that
 * sum.
 *
 * Its statistics are the largest element and the sum, in that order.
 */
class softmax_kernel
{
public:
	using statistics_type = std::array<double, 2>;
	using reduction_type = reduction_element_adaptor<softmax_reduction_kernel>;

	static REXLIB_CONST_CONSTEXPR std::size_t pass_count = 1;

	/**
	 * @brief Make the reduction.
	 *
	 * @param pass The pass, 0.
	 * @param previous The statistics of the pass before. They are not read.
	 * @return reduction_type The reduction.
	 */
	reduction_type make_reduction(
		std::size_t pass,
		const statistics_type &previous
	) const noexcept;

	/**
	 * @brief Make the map of a batch element.
	 *
	 * @tparam Value The element type of the value.
	 * @param statistics The statistics of the reduction.
	 * @param inputs The value, placed at the batch element.
	 * @return softmax_map_kernel The map.
	 */
	template <typename Value>
	softmax_map_kernel make_map(
		const statistics_type &statistics,
		const std::tuple<const Value*> &inputs
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_kernel.inl"
