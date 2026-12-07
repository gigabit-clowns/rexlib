// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{

class joint_layout;

namespace cpu
{

/**
 * @brief Walk a range of the positions of a slab of a scan, several runs
 * at a time.
 *
 * The visitor is invoked as `visitor(runs)`, where `runs` is a
 * `span<const scan_run<OperandCount>>` holding consecutive runs of the
 * range, in order. It holds at least one run and at most
 * REXLIB_MAXIMUM_SCAN_BLOCK_RUNS. Between them the calls hold every
 * position of the range once.
 *
 * @tparam OperandCount The number of operands of the slab layout.
 * @tparam Visitor Functor invoked once per group of runs.
 * @param slab_layout The layout of a slab, as scan_layout_plan gives it.
 * @param begin The linear position of the first position walked.
 * @param end The linear position past the last one walked. Not past the
 * end of the layout.
 * @param visitor The visitor.
 */
template <std::size_t OperandCount, typename Visitor>
void walk_scan_runs(
	const joint_layout &slab_layout,
	std::size_t begin,
	std::size_t end,
	const Visitor &visitor
);

} // namespace cpu
} // namespace rexlib

#include "scan_run_walk.inl"
