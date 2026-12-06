// SPDX-License-Identifier: GPL-3.0-only

#include "scan_run_walk.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/loops/layout_run_walk.hpp>
#include <backends/cpu/skeletons/scan/scan_run.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <array>

namespace rexlib
{
namespace cpu
{

template <std::size_t OperandCount, typename Visitor>
inline
void walk_scan_runs(
	const joint_layout &slab_layout,
	std::size_t begin,
	std::size_t end,
	const Visitor &visitor
)
{
	using run_type = scan_run<OperandCount>;

	std::array<run_type, REXLIB_MAXIMUM_SCAN_BLOCK_RUNS> runs;
	std::size_t run_count = 0;
	joint_cursor cursor;
	walk_layout_runs(
		slab_layout,
		cursor,
		begin,
		end,
		[&] (std::size_t, std::size_t count)
		{
			if (run_count == runs.size())
			{
				visitor(span<const run_type>(runs.data(), run_count));
				run_count = 0;
			}

			typename run_type::offsets_type offsets;
			std::copy_n(
				cursor.get_offsets().begin(),
				OperandCount,
				offsets.begin()
			);
			runs[run_count] = run_type(offsets, count);
			++run_count;
		}
	);

	if (run_count > 0)
	{
		visitor(span<const run_type>(runs.data(), run_count));
	}
}

} // namespace cpu
} // namespace rexlib
