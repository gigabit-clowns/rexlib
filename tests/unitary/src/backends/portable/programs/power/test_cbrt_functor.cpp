// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/cbrt_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"cbrt_functor should take the cube root of a floating point element",
	"[cbrt_functor]"
)
{
	const cbrt_functor cbrt;

	CHECK_THAT( cbrt(27.0), WithinRel(3.0, 1e-14) );
	CHECK_THAT( cbrt(-8.0F), WithinRel(-2.0F, 1e-6F) );
	CHECK( std::is_same<decltype(cbrt(1.0F)), float>::value );
}

TEST_CASE(
	"cbrt_functor should keep the zeros, the infinities and a NaN",
	"[cbrt_functor]"
)
{
	const cbrt_functor cbrt;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( cbrt(0.0) == 0.0 );
	CHECK_FALSE( std::signbit(cbrt(0.0)) );
	CHECK( std::signbit(cbrt(-0.0)) );
	CHECK( cbrt(infinity) == infinity );
	CHECK( cbrt(-infinity) == -infinity );
	CHECK( std::isnan(cbrt(nan)) );
}
