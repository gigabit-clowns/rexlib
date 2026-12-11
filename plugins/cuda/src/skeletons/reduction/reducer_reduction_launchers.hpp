// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_launcher.hpp"

#include "../../loops/element_index_tags.hpp"

namespace rexlib
{
namespace cuda
{

/**
 * @brief The launchers of the reduction that computes an operation with a
 * portable reducer.
 *
 * Declared here for the builder, which a host source compiles. Defined in
 * `reducer_reduction_launch.hpp`, which only a CUDA source includes: the
 * launch table source of the program instantiates this type explicitly, and
 * that is the one definition its builder links to.
 *
 * @tparam Op The operation. Its type rule has one pivot, and it has one
 * output.
 * @tparam Reducer The portable reducer of the operation, default
 * constructible.
 * @tparam Indexing The index the reducer is handed after the elements:
 * nothing for @ref no_index_tag, and the linear index of the element
 * within the reduced space for @ref linear_index_tag.
 */
template <typename Op, typename Reducer, typename Indexing = no_index_tag>
struct reducer_reduction_launchers
{
	/// The index the reducer is handed, which the builder plans counters
	/// for.
	using indexing_type = Indexing;

	using table_type = reduction_launch_table<
		Op::input_operand_count,
		Indexing::count
	>;

	/**
	 * @brief Get the launchers.
	 *
	 * @return const table_type& One launcher for each element type the type
	 * rule of @p Op admits for its pivot.
	 */
	static const table_type& get() noexcept;
};

} // namespace cuda
} // namespace rexlib
