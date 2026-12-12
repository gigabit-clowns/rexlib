// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/indexing/along_axis_position.hpp>

#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"along_axis_position should name the position of an index in the line",
	"[along_axis_position]"
)
{
	CHECK( along_axis_position(0, 4) == 0 );
	CHECK( along_axis_position(2, 4) == 2 );
	CHECK( along_axis_position(3, 4) == 3 );
}

TEST_CASE(
	"along_axis_position should count an index below zero from the end",
	"[along_axis_position]"
)
{
	CHECK( along_axis_position(-1, 4) == 3 );
	CHECK( along_axis_position(-4, 4) == 0 );
}

TEST_CASE(
	"along_axis_position should take the nearest end outside the line",
	"[along_axis_position]"
)
{
	using limits = std::numeric_limits<std::int64_t>;

	CHECK( along_axis_position(4, 4) == 3 );
	CHECK( along_axis_position(-5, 4) == 0 );
	CHECK( along_axis_position(limits::max(), 4) == 3 );
	CHECK( along_axis_position(limits::min(), 4) == 0 );
	CHECK( along_axis_position(limits::min(), limits::max()) == 0 );
	CHECK( along_axis_position(-1, limits::max()) == limits::max() - 1 );
}

TEST_CASE(
	"along_axis_position should name the one element of a line of one",
	"[along_axis_position]"
)
{
	CHECK( along_axis_position(-3, 1) == 0 );
	CHECK( along_axis_position(0, 1) == 0 );
	CHECK( along_axis_position(7, 1) == 0 );
}
