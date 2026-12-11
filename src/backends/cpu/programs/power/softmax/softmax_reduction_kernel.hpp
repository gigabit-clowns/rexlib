// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "softmax_statistics.hpp"

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduction kernel computing the statistics of a softmax.
 *
 * It accumulates as `logsumexp` does, through
 * @ref portable::logsumexp_reducer and folded serially, and finalizes to
 * the largest element and the sum of the exponentials of all the elements
 * relative to it.
 *
 * When the largest element is not finite the sum is not a number.
 */
class softmax_reduction_kernel
	: public reducer_reduction_kernel<portable::logsumexp_reducer>
{
public:
	/// Folded serially, as `logsumexp` is.
	static REXLIB_CONST_CONSTEXPR bool reassociable_fold = false;

	/**
	 * @brief The accumulator of the reducer, from the input's type alone:
	 * the output is the statistics.
	 *
	 * @tparam Outputs type_list of the output element types.
	 * @tparam Inputs type_list of the input element types.
	 */
	template <typename Outputs, typename Inputs>
	struct accumulators
	{
		using type = type_list<
			portable::logsumexp_accumulator<
				typename element_compute_type<
					typename type_list_element<0, Inputs>::type
				>::type
			>
		>;
	};

	/**
	 * @brief Write the statistics of a block.
	 *
	 * @param statistics The statistics.
	 * @param accumulator The largest element accumulated and the sum of
	 * the others relative to it.
	 * @param count The number of elements.
	 */
	template <typename Accumulator>
	void finalize(
		softmax_statistics *statistics,
		const Accumulator &accumulator,
		std::size_t count
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "softmax_reduction_kernel.inl"
