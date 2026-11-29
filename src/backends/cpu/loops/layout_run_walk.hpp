// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Walk a range of the positions of a layout one run at a time.
 *
 * A run is a stretch of consecutive positions along the innermost axis.
 * The visitor is invoked as `visitor(position, count)` with the cursor
 * placed at the first position of the run, where `position` is the linear
 * position of that one and `count` the number of positions of the run.
 * Two walks of adjacent ranges visit between them the positions one walk
 * of both ranges visits.
 *
 * @tparam Visitor Functor invoked once per run.
 * @param layout The layout.
 * @param cursor The cursor to walk with. It is placed anew.
 * @param begin The linear position of the first position walked.
 * @param end The linear position past the last one walked. Not past the
 * end of the layout.
 * @param visitor The visitor.
 */
template <typename Visitor>
void walk_layout_runs(
	const joint_layout &layout,
	joint_cursor &cursor,
	std::size_t begin,
	std::size_t end,
	const Visitor &visitor
);

/**
 * @brief Walk positions of a layout one run at a time, from a cursor that
 * is already placed.
 *
 * As @ref walk_layout_runs, with `position` counted from the position the
 * cursor is placed at.
 *
 * @tparam Visitor Functor invoked once per run.
 * @param layout The layout.
 * @param cursor The cursor, placed at the first position walked.
 * @param run The number of positions left in the run the cursor is placed
 * in, as the call that placed it returned. Not zero.
 * @param count The number of positions walked. Not zero, and not past the
 * end of the layout.
 * @param visitor The visitor.
 */
template <typename Visitor>
void walk_placed_layout_runs(
	const joint_layout &layout,
	joint_cursor &cursor,
	std::size_t run,
	std::size_t count,
	const Visitor &visitor
);

} // namespace cpu
} // namespace rexlib

#include "layout_run_walk.inl"
