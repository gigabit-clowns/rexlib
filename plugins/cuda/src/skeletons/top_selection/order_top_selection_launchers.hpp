// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "top_selection_launcher.hpp"

namespace rexlib
{
namespace cuda
{

/**
 * @brief The launchers of the selection that keeps the elements a portable
 * order puts first.
 *
 * Of each line, the elements kept are those that rank first as
 * portable::ranks_before tells with the order, each before the next, and
 * their positions. The values are copied as the input holds them.
 *
 * Declared here for the builder, which a host source compiles. Defined in
 * `order_top_selection_launch.hpp`, which only a CUDA source includes: the
 * launch table source of the program instantiates this type explicitly,
 * and that is the one definition its builder links to.
 *
 * @tparam Op The operation. Its type rule has one pivot, which the input
 * supplies, and it has two outputs and one input.
 * @tparam Order The portable order of the operation, default
 * constructible, invoked as order(x, y) with two values in the compute
 * type of the input.
 */
template <typename Op, typename Order>
struct order_top_selection_launchers
{
	using table_type = top_selection_launch_table;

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
