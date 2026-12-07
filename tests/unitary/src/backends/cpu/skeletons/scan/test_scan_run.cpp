// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/scan/scan_run.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"scan_run should hold where it starts in both operands and its count",
	"[scan_run]"
)
{
	const scan_run run(12, -7, 5);

	CHECK( run.get_result_offset() == 12 );
	CHECK( run.get_value_offset() == -7 );
	CHECK( run.get_count() == 5 );
}

TEST_CASE(
	"scan_run should have no elements when default constructed",
	"[scan_run]"
)
{
	const scan_run run;

	CHECK( run.get_result_offset() == 0 );
	CHECK( run.get_value_offset() == 0 );
	CHECK( run.get_count() == 0 );
}
