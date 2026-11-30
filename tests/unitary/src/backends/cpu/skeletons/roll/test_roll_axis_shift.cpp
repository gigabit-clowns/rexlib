// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/roll/roll_axis_shift.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"roll_axis_shift stores the axis and shift it is given",
	"[roll_axis_shift]"
)
{
	const roll_axis_shift shift(2, 5);

	CHECK( shift.get_axis() == 2 );
	CHECK( shift.get_shift() == 5 );
}
