// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>

#include <rexlib/backends/portable/programs/power/softmax_statistics_reducer.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

/**
 * @brief Reduction kernel computing the statistics of a softmax.
 *
 * It computes what @ref portable::softmax_statistics_reducer says, folded
 * serially as `logsumexp` is.
 */
class softmax_reduction_kernel
	: public reducer_reduction_kernel<portable::softmax_statistics_reducer>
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
};

} // namespace cpu
} // namespace rexlib
