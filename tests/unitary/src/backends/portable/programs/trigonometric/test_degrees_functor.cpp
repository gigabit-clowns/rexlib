// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/degrees_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"degrees_functor should convert a floating point angle from radians to "
	"degrees",
	"[degrees_functor]"
)
{
	const degrees_functor degrees;
	const double pi = std::acos(-1.0);

	CHECK_THAT( degrees(pi), WithinRel(180.0, 1e-14) );
	CHECK_THAT( degrees(-pi / 2.0), WithinRel(-90.0, 1e-14) );
	CHECK_THAT( degrees(static_cast<float>(pi)), WithinRel(180.0F, 1e-6F) );
	CHECK( degrees(0.0) == 0.0 );
	CHECK( std::is_same<decltype(degrees(1.0F)), float>::value );
}

TEST_CASE(
	"degrees_functor should multiply by the value of its type nearest to the "
	"degrees in a radian",
	"[degrees_functor]"
)
{
	const degrees_functor degrees;

	CHECK( degrees(1.0) == 57.29577951308232 );
	CHECK( degrees(1.0F) == 57.29578F );
}

TEST_CASE(
	"degrees_functor should keep the infinities and a NaN",
	"[degrees_functor]"
)
{
	const degrees_functor degrees;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( degrees(infinity) == infinity );
	CHECK( degrees(-infinity) == -infinity );
	CHECK( std::isnan(degrees(nan)) );
}
