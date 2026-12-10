// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/rounding/round_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"round_functor should round a floating point element to the nearest "
	"integer",
	"[round_functor]"
)
{
	const round_functor round;

	CHECK( round(1.25) == 1.0 );
	CHECK( round(1.75) == 2.0 );
	CHECK( round(-1.25) == -1.0 );
	CHECK( round(-1.75F) == -2.0F );
	CHECK( std::is_same<decltype(round(1.0F)), float>::value );
}

TEST_CASE(
	"round_functor should round a half to the even integer",
	"[round_functor]"
)
{
	const round_functor round;

	CHECK( round(0.5) == 0.0 );
	CHECK( round(1.5) == 2.0 );
	CHECK( round(2.5) == 2.0 );
	CHECK( round(-1.5) == -2.0 );
	CHECK( round(-2.5F) == -2.0F );
	CHECK( round(3.5F) == 4.0F );
}

TEST_CASE(
	"round_functor should keep an integer, the infinities and a NaN",
	"[round_functor]"
)
{
	const round_functor round;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( round(9007199254740992.0) == 9007199254740992.0 );
	CHECK( round(-7.0F) == -7.0F );
	CHECK( round(infinity) == infinity );
	CHECK( round(-infinity) == -infinity );
	CHECK( std::isnan(round(nan)) );
}
