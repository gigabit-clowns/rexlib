// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_launcher.hpp"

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
 */
template <typename Op, typename Reducer>
struct reducer_reduction_launchers
{
	using table_type = reduction_launch_table<Op::input_operand_count>;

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
