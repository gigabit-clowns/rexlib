// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/rounding/trunc_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"trunc_functor should round a floating point element towards zero",
	"[trunc_functor]"
)
{
	const trunc_functor trunc;

	CHECK( trunc(2.7) == 2.0 );
	CHECK( trunc(-2.7) == -2.0 );
	CHECK( trunc(5.0F) == 5.0F );
	CHECK( trunc(0.75F) == 0.0F );
	CHECK( std::is_same<decltype(trunc(1.0F)), float>::value );
}

TEST_CASE(
	"trunc_functor should keep the sign of a zero, the infinities and a NaN",
	"[trunc_functor]"
)
{
	const trunc_functor trunc;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( trunc(-0.5) == 0.0 );
	CHECK( std::signbit(trunc(-0.5)) );
	CHECK_FALSE( std::signbit(trunc(0.5)) );
	CHECK( trunc(infinity) == infinity );
	CHECK( trunc(-infinity) == -infinity );
	CHECK( std::isnan(trunc(nan)) );
}
