// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/rounding/ceil_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"ceil_functor should round a floating point element upwards",
	"[ceil_functor]"
)
{
	const ceil_functor ceil;

	CHECK( ceil(2.1) == 3.0 );
	CHECK( ceil(-2.1) == -2.0 );
	CHECK( ceil(5.0F) == 5.0F );
	CHECK( ceil(0.25F) == 1.0F );
	CHECK( std::is_same<decltype(ceil(1.0F)), float>::value );
}

TEST_CASE(
	"ceil_functor should keep the sign of a zero, the infinities and a NaN",
	"[ceil_functor]"
)
{
	const ceil_functor ceil;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( ceil(-0.5) == 0.0 );
	CHECK( std::signbit(ceil(-0.5)) );
	CHECK( std::signbit(ceil(-0.0)) );
	CHECK( ceil(infinity) == infinity );
	CHECK( ceil(-infinity) == -infinity );
	CHECK( std::isnan(ceil(nan)) );
}
