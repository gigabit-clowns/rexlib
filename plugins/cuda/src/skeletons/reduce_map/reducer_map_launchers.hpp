// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduce_map_launcher.hpp"

namespace rexlib
{
namespace cuda
{

/**
 * @brief The launchers of the reduce-map that computes an operation with a
 * portable reducer of statistics and a portable functor that maps with
 * them.
 *
 * Declared here for the builder, which a host source compiles. Defined in
 * `reducer_map_launch.hpp`, which only a CUDA source includes: the launch
 * table source of the program instantiates this type explicitly, and that
 * is the one definition its builder links to.
 *
 * @tparam Op The operation. Its type rule has one pivot.
 * @tparam Reducer The portable reducer of the statistics of a block,
 * default constructible. Its `finalize` gives the statistics, and its
 * accumulator depends on the type of the first input alone.
 * @tparam MapFunctor The portable functor of the map, default
 * constructible. It is called with the elements of the inputs and then the
 * statistics of their block, and returns the element of the output.
 */
template <typename Op, typename Reducer, typename MapFunctor>
struct reducer_map_launchers
{
	using table_type = reduce_map_launch_table<
		Op::output_operand_count,
		Op::input_operand_count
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
