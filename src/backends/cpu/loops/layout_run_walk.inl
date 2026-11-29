// SPDX-License-Identifier: GPL-3.0-only

#include "layout_run_walk.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename Visitor>
inline
void walk_layout_runs(
	const joint_layout &layout,
	joint_cursor &cursor,
	std::size_t begin,
	std::size_t end,
	const Visitor &visitor
)
{
	if (begin >= end)
	{
		return;
	}

	// seek() reports a run of one for a layout of no axes, which holds one
	// position, and zero for a layout that holds none.
	const auto run = layout.seek(cursor, begin);
	if (run == 0)
	{
		return;
	}

	walk_placed_layout_runs(
		layout,
		cursor,
		run,
		end - begin,
		[&visitor, begin] (std::size_t position, std::size_t count)
		{
			visitor(begin + position, count);
		}
	);
}

template <typename Visitor>
inline
void walk_placed_layout_runs(
	const joint_layout &layout,
	joint_cursor &cursor,
	std::size_t run,
	std::size_t count,
	const Visitor &visitor
)
{
	REXLIB_ASSERT( run > 0 );
	REXLIB_ASSERT( count > 0 );

	std::size_t position = 0;
	for (;;)
	{
		// Never more than what is left of the run, so that the visitor is
		// handed one stretch of one axis, and never more than what is left
		// to walk.
		const auto length = std::min(run, count - position);
		visitor(position, length);

		position += length;
		if (position == count)
		{
			// The cursor is left where the last run started.
			break;
		}

		run = layout.next(cursor, length);
		REXLIB_ASSERT( run > 0 ); // The walk went past the end of the layout.
	}
}

} // namespace cpu
} // namespace rexlib
