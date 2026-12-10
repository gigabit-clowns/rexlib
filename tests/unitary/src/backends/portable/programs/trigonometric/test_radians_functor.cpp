// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/radians_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"radians_functor should convert a floating point angle from degrees to "
	"radians",
	"[radians_functor]"
)
{
	const radians_functor radians;
	const double pi = std::acos(-1.0);

	CHECK_THAT( radians(180.0), WithinRel(pi, 1e-14) );
	CHECK_THAT( radians(-90.0), WithinRel(-pi / 2.0, 1e-14) );
	CHECK_THAT( radians(180.0F), WithinRel(3.1415927F, 1e-6F) );
	CHECK( radians(0.0) == 0.0 );
	CHECK( std::is_same<decltype(radians(1.0F)), float>::value );
}

TEST_CASE(
	"radians_functor should multiply by the value of its type nearest to the "
	"radians in a degree",
	"[radians_functor]"
)
{
	const radians_functor radians;

	CHECK( radians(1.0) == 0.017453292519943295 );
	CHECK( radians(1.0F) == 0.017453292F );
}

TEST_CASE(
	"radians_functor should keep the infinities and a NaN",
	"[radians_functor]"
)
{
	const radians_functor radians;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( radians(infinity) == infinity );
	CHECK( radians(-infinity) == -infinity );
	CHECK( std::isnan(radians(nan)) );
}
