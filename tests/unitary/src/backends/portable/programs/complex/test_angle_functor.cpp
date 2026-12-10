// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/complex/angle_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"angle_functor should give no angle to a floating point element right of "
	"the origin and half a turn to one left of it",
	"[angle_functor]"
)
{
	const angle_functor angle;
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( angle(1.5) == 0.0 );
	CHECK( angle(infinity) == 0.0 );
	CHECK( angle(-2.0) == 3.141592653589793 );
	CHECK( angle(-infinity) == 3.141592653589793 );
	CHECK( angle(-1.0F) == 3.1415927F );
	CHECK( std::is_same<decltype(angle(1.0F)), float>::value );
}

TEST_CASE(
	"angle_functor should read the sign of a zero",
	"[angle_functor]"
)
{
	const angle_functor angle;

	CHECK( angle(0.0) == 0.0 );
	CHECK_FALSE( std::signbit(angle(0.0)) );
	CHECK( angle(-0.0) == 3.141592653589793 );
}

TEST_CASE(
	"angle_functor should give a NaN for a NaN of either sign",
	"[angle_functor]"
)
{
	const angle_functor angle;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( std::isnan(angle(nan)) );
	CHECK( std::isnan(angle(std::copysign(nan, -1.0))) );
	CHECK( std::isnan(angle(std::numeric_limits<float>::quiet_NaN())) );
}

TEST_CASE(
	"angle_functor should take the argument of a complex element",
	"[angle_functor]"
)
{
	const angle_functor angle;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK_THAT( angle(standard(0.0F, 1.0F)), WithinRel(pi / 2.0, 1e-6) );
	CHECK_THAT( angle(standard(-1.0F, 0.0F)), WithinRel(pi, 1e-6) );
	CHECK_THAT( angle(standard(1.0F, -1.0F)), WithinRel(-pi / 4.0, 1e-6) );
	CHECK_THAT( angle(stand_in(1.0, 1.0)), WithinRel(pi / 4.0, 1e-14) );
	CHECK_THAT( angle(stand_in(-1.0, -0.0)), WithinRel(-pi, 1e-14) );
}

TEST_CASE(
	"angle_functor should return a real element for a complex one",
	"[angle_functor]"
)
{
	const angle_functor angle;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK(
		std::is_same<decltype(angle(standard(1.0F, 0.0F))), float>::value
	);
	CHECK(
		std::is_same<decltype(angle(stand_in(1.0, 0.0))), double>::value
	);
}
