// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../elementwise/test_functor_launch_table.hpp"

#include <skeletons/reduction/reducer_reduction_launchers.hpp>
#include <skeletons/reduction/reduction_launcher.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Tell whether an entry of a reduction launch table holds a launcher,
 * and check that its accumulator is described exactly when it does.
 *
 * @tparam Inputs The number of inputs of the reduction.
 * @tparam Counters The number of counters of its reduced layout.
 * @param launcher The entry.
 * @return true If there is a launcher.
 */
template <std::size_t Inputs, std::size_t Counters>
bool has_launcher(const reduction_launcher<Inputs, Counters> &launcher)
{
	const bool has_launch = launcher.launch != nullptr;
	CHECK( (launcher.accumulator_size != 0) == has_launch );
	CHECK( (launcher.accumulator_alignment != 0) == has_launch );
	return has_launch;
}

/**
 * @brief Check that the launchers of an operation that a portable reducer
 * computes are those of the element types the operation takes, when every
 * input takes the type of the pivot of its type rule.
 *
 * @tparam Reducer The reducer.
 * @tparam Indexing The index the reducer is handed.
 * @tparam Support The predicate of the launchers over the pivot.
 * @tparam Op The operation.
 * @param operation The operation, with parameters its signature accepts on
 * operands of @p extents.
 * @param extents The extents of every input, rank zero by default.
 * @return std::size_t The number of launchers.
 */
template <
	typename Reducer,
	typename Indexing = no_index_tag,
	template <typename...> class Support = rule_always_supported,
	typename Op
>
std::size_t check_reducer_launch_table(
	const Op &operation,
	const std::vector<std::size_t> &extents = {}
)
{
	return check_launch_table<Support>(
		operation,
		reducer_reduction_launchers<Op, Reducer, Indexing, Support>::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>(Op::input_operand_count, pivot);
		},
		extents
	);
}

} // namespace cuda
} // namespace rexlib
