// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/element_index_tags.hpp>

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>

#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The index a batch loop over a batched_core_layout_plan is handed
 * for an index within the core: the batch part of the counter for a linear
 * one, and none otherwise.
 *
 * @tparam CoreIndexing The index within the core.
 */
template <typename CoreIndexing>
using batch_indexing_of = typename std::conditional<
	std::is_same<CoreIndexing, linear_index_tag>::value,
	linear_index_tag,
	no_index_tag
>::type;

/**
 * @brief Get the index a batched_core_layout_plan adds for a kernel that is
 * handed none.
 *
 * @return batched_core_indexing None.
 */
constexpr batched_core_indexing to_batched_core_indexing(
	no_index_tag /*indexing*/
) noexcept
{
	return batched_core_indexing::none;
}

/**
 * @brief Get the index a batched_core_layout_plan adds for a kernel that is
 * handed the linear index.
 *
 * @return batched_core_indexing The counter, split between the layouts.
 */
constexpr batched_core_indexing to_batched_core_indexing(
	linear_index_tag /*indexing*/
) noexcept
{
	return batched_core_indexing::linear;
}

/**
 * @brief Get the index a batched_core_layout_plan adds for a kernel that is
 * handed the position along each core axis.
 *
 * @return batched_core_indexing The position along each core axis.
 */
constexpr batched_core_indexing to_batched_core_indexing(
	multidimensional_index_tag /*indexing*/
) noexcept
{
	return batched_core_indexing::per_core_axis;
}

} // namespace cpu
} // namespace rexlib
