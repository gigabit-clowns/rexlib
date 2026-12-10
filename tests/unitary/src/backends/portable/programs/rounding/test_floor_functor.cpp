// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/rounding/floor_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"floor_functor should round a floating point element downwards",
	"[floor_functor]"
)
{
	const floor_functor floor;

	CHECK( floor(2.9) == 2.0 );
	CHECK( floor(-2.1) == -3.0 );
	CHECK( floor(5.0F) == 5.0F );
	CHECK( floor(-0.25F) == -1.0F );
	CHECK( std::is_same<decltype(floor(1.0F)), float>::value );
}

TEST_CASE(
	"floor_functor should keep the sign of a zero, the infinities and a NaN",
	"[floor_functor]"
)
{
	const floor_functor floor;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( floor(0.5) == 0.0 );
	CHECK_FALSE( std::signbit(floor(0.5)) );
	CHECK( std::signbit(floor(-0.0)) );
	CHECK( floor(infinity) == infinity );
	CHECK( floor(-infinity) == -infinity );
	CHECK( std::isnan(floor(nan)) );
}
