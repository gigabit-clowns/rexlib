// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/hypot_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"hypot_functor should take the length of the hypotenuse of two floating "
	"point legs",
	"[hypot_functor]"
)
{
	const hypot_functor hypot;

	CHECK_THAT( hypot(3.0, 4.0), WithinRel(5.0, 1e-14) );
	CHECK_THAT( hypot(-5.0F, 12.0F), WithinRel(13.0F, 1e-6F) );
	CHECK( hypot(0.0, 0.0) == 0.0 );
	CHECK( hypot(0.0, -2.0) == 2.0 );
	CHECK( std::is_same<decltype(hypot(1.0F, 1.0F)), float>::value );
}

TEST_CASE(
	"hypot_functor should hold a length whose square overflows or underflows",
	"[hypot_functor]"
)
{
	const hypot_functor hypot;

	CHECK_THAT( hypot(1e200, 1e200), WithinRel(1.4142135623730951e200, 1e-14) );
	CHECK_THAT(
		hypot(1e-200, 1e-200),
		WithinRel(1.4142135623730951e-200, 1e-14)
	);
}

TEST_CASE(
	"hypot_functor should give an infinity for an infinite leg, whatever the "
	"other",
	"[hypot_functor]"
)
{
	const hypot_functor hypot;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( hypot(infinity, 1.0) == infinity );
	CHECK( hypot(1.0, -infinity) == infinity );
	CHECK( hypot(infinity, nan) == infinity );
	CHECK( std::isnan(hypot(nan, 1.0)) );
}
