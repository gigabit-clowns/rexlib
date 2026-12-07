// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/scan/scan_run.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"scan_run should hold where it starts in every operand and its count",
	"[scan_run]"
)
{
	const scan_run<3> run({{ 12, -7, 4 }}, 5);

	CHECK( run.get_offset(0) == 12 );
	CHECK( run.get_offset(1) == -7 );
	CHECK( run.get_offset(2) == 4 );
	CHECK( run.get_count() == 5 );
}

TEST_CASE(
	"scan_run should have no elements when default constructed",
	"[scan_run]"
)
{
	const scan_run<2> run;

	CHECK( run.get_offset(0) == 0 );
	CHECK( run.get_offset(1) == 0 );
	CHECK( run.get_count() == 0 );
}
