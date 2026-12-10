// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/rounding.hpp>

#include <cmath>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"round_half_to_even should round to the nearest integer",
	"[rounding]"
)
{
	CHECK( round_half_to_even(1.25) == 1.0 );
	CHECK( round_half_to_even(1.75) == 2.0 );
	CHECK( round_half_to_even(-1.25) == -1.0 );
	CHECK( round_half_to_even(-1.75) == -2.0 );
	CHECK( round_half_to_even(3.0F) == 3.0F );
}

TEST_CASE(
	"round_half_to_even should send a half to the even neighbour",
	"[rounding]"
)
{
	CHECK( round_half_to_even(0.5) == 0.0 );
	CHECK( round_half_to_even(1.5) == 2.0 );
	CHECK( round_half_to_even(2.5) == 2.0 );
	CHECK( round_half_to_even(-0.5) == 0.0 );
	CHECK( round_half_to_even(-1.5) == -2.0 );
	CHECK( round_half_to_even(-2.5F) == -2.0F );
}

TEST_CASE(
	"round_half_to_even should return a value without a fractional part as "
	"it is",
	"[rounding]"
)
{
	const auto large = 9007199254740994.0; // Above 2^53.

	CHECK( round_half_to_even(large) == large );
	CHECK( round_half_to_even(-large) == -large );
}

TEST_CASE(
	"round_half_to_even should return a value that is not finite as it is",
	"[rounding]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();

	CHECK( round_half_to_even(infinity) == infinity );
	CHECK( round_half_to_even(-infinity) == -infinity );
	CHECK( std::isnan(round_half_to_even(not_a_number)) );
}
