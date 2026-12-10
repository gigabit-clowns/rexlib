// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/atan2_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"atan2_functor should take the angle of a point of each quadrant",
	"[atan2_functor]"
)
{
	const atan2_functor atan2;
	const double pi = std::acos(-1.0);

	CHECK_THAT( atan2(1.0, 1.0), WithinRel(pi / 4.0, 1e-14) );
	CHECK_THAT( atan2(1.0, -1.0), WithinRel(3.0 * pi / 4.0, 1e-14) );
	CHECK_THAT( atan2(-1.0, -1.0), WithinRel(-3.0 * pi / 4.0, 1e-14) );
	CHECK_THAT( atan2(-1.0, 1.0), WithinRel(-pi / 4.0, 1e-14) );
	CHECK_THAT( atan2(1.0F, 1.0F), WithinRel(0.78539816F, 1e-6F) );
	CHECK( std::is_same<decltype(atan2(1.0F, 1.0F)), float>::value );
}

TEST_CASE(
	"atan2_functor should take the ordinate first and the abscissa second",
	"[atan2_functor]"
)
{
	const atan2_functor atan2;
	const double pi = std::acos(-1.0);

	CHECK_THAT( atan2(1.0, 0.0), WithinRel(pi / 2.0, 1e-14) );
	CHECK( atan2(0.0, 1.0) == 0.0 );
}

TEST_CASE(
	"atan2_functor should read the sign of a zero ordinate",
	"[atan2_functor]"
)
{
	const atan2_functor atan2;
	const double pi = std::acos(-1.0);

	CHECK_THAT( atan2(0.0, -1.0), WithinRel(pi, 1e-14) );
	CHECK_THAT( atan2(-0.0, -1.0), WithinRel(-pi, 1e-14) );
	CHECK( std::signbit(atan2(-0.0, 1.0)) );
}

TEST_CASE(
	"atan2_functor should give a NaN when either coordinate is one",
	"[atan2_functor]"
)
{
	const atan2_functor atan2;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( std::isnan(atan2(nan, 1.0)) );
	CHECK( std::isnan(atan2(1.0, nan)) );
}
