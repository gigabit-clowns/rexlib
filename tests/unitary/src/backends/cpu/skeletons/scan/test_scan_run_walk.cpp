// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/scan/scan_run_walk.hpp>

#include <backends/cpu/config.hpp>
#include <backends/cpu/skeletons/scan/scan_run.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// A layout of rows of a given length over two operands: the first with a
// gap of one element after every row, the second contiguous.
joint_layout make_gapped_layout(std::size_t row_count, std::size_t row_length)
{
	const std::vector<std::size_t> extents = { row_count, row_length };
	const std::vector<std::ptrdiff_t> gapped = {
		static_cast<std::ptrdiff_t>(row_length + 1),
		1
	};
	const std::vector<std::ptrdiff_t> contiguous = {
		static_cast<std::ptrdiff_t>(row_length),
		1
	};

	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	builder.add_operand(make_span(extents), make_span(gapped), 0);
	builder.add_operand(make_span(extents), make_span(contiguous), 0);
	return builder.build();
}

// The runs of a range of a layout, in order, and the sizes of the groups
// they were handed in.
std::vector<scan_run<2>> collect_runs(
	const joint_layout &layout,
	std::size_t begin,
	std::size_t end,
	std::vector<std::size_t> &group_sizes
)
{
	std::vector<scan_run<2>> result;
	walk_scan_runs<2>(
		layout,
		begin,
		end,
		[&] (span<const scan_run<2>> runs)
		{
			group_sizes.push_back(runs.size());
			result.insert(result.end(), runs.begin(), runs.end());
		}
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"walk_scan_runs should hand the runs of a range with where each starts "
	"in every operand",
	"[scan_run_walk]"
)
{
	const auto layout = make_gapped_layout(3, 4);
	std::vector<std::size_t> group_sizes;

	const auto runs = collect_runs(layout, 2, 11, group_sizes);

	CHECK( group_sizes == std::vector<std::size_t>{ 3 } );
	REQUIRE( runs.size() == 3 );
	CHECK( runs[0].get_offset(0) == 2 );
	CHECK( runs[0].get_offset(1) == 2 );
	CHECK( runs[0].get_count() == 2 );
	CHECK( runs[1].get_offset(0) == 5 );
	CHECK( runs[1].get_offset(1) == 4 );
	CHECK( runs[1].get_count() == 4 );
	CHECK( runs[2].get_offset(0) == 10 );
	CHECK( runs[2].get_offset(1) == 8 );
	CHECK( runs[2].get_count() == 3 );
}

TEST_CASE(
	"walk_scan_runs should hand no more runs at a time than a block holds",
	"[scan_run_walk]"
)
{
	const std::size_t row_count = 2 * REXLIB_MAXIMUM_SCAN_BLOCK_RUNS + 3;
	const auto layout = make_gapped_layout(row_count, 2);
	std::vector<std::size_t> group_sizes;

	const auto runs = collect_runs(layout, 0, 2 * row_count, group_sizes);

	CHECK(
		group_sizes == std::vector<std::size_t>{
			REXLIB_MAXIMUM_SCAN_BLOCK_RUNS,
			REXLIB_MAXIMUM_SCAN_BLOCK_RUNS,
			3
		}
	);
	REQUIRE( runs.size() == row_count );
	for (std::size_t i = 0; i < row_count; ++i)
	{
		CHECK( runs[i].get_offset(0) == static_cast<std::ptrdiff_t>(3 * i) );
		CHECK( runs[i].get_offset(1) == static_cast<std::ptrdiff_t>(2 * i) );
		CHECK( runs[i].get_count() == 2 );
	}
}

TEST_CASE(
	"walk_scan_runs should not call the visitor for an empty range",
	"[scan_run_walk]"
)
{
	const auto layout = make_gapped_layout(3, 4);
	std::vector<std::size_t> group_sizes;

	CHECK( collect_runs(layout, 5, 5, group_sizes).empty() );
	CHECK( group_sizes.empty() );
}
