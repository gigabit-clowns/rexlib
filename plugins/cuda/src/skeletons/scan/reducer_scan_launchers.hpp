// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "scan_launcher.hpp"

namespace rexlib
{
namespace cuda
{

/**
 * @brief The launchers of the scan that computes an operation with a
 * portable reducer.
 *
 * Element i of a line is the merge of the elements 0 to i, each lifted:
 * the scan of the reducer, which it uses only to lift and to merge. Its
 * accumulator is the compute type of the output, which every element is
 * stored as, and its `finalize` is not called.
 *
 * Declared here for the builder, which a host source compiles. Defined in
 * `reducer_scan_launch.hpp`, which only a CUDA source includes: the launch
 * table source of the program instantiates this type explicitly, and that
 * is the one definition its builder links to.
 *
 * @tparam Op The operation. Its type rule has one pivot, and it has one
 * output and one input.
 * @tparam Reducer The portable reducer of the operation, default
 * constructible.
 */
template <typename Op, typename Reducer>
struct reducer_scan_launchers
{
	using table_type = scan_launch_table;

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
