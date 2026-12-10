// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/sin_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"sin_functor should take the sine of a floating point angle",
	"[sin_functor]"
)
{
	const sin_functor sin;
	const double pi = std::acos(-1.0);

	CHECK( sin(0.0) == 0.0 );
	CHECK_THAT( sin(pi / 2.0), WithinRel(1.0, 1e-14) );
	CHECK_THAT( sin(pi / 6.0), WithinRel(0.5, 1e-14) );
	CHECK_THAT( sin(-1.0F), WithinRel(-0.84147098F, 1e-6F) );
	CHECK( std::is_same<decltype(sin(1.0F)), float>::value );
}

TEST_CASE(
	"sin_functor should keep the sign of a zero and give a NaN for an angle "
	"that is not finite",
	"[sin_functor]"
)
{
	const sin_functor sin;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::signbit(sin(-0.0)) );
	CHECK( std::isnan(sin(infinity)) );
	CHECK( std::isnan(sin(nan)) );
}

TEST_CASE(
	"sin_functor should take the sine of a complex angle",
	"[sin_functor]"
)
{
	const sin_functor sin;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// sin(i) = i sinh(1)
	{
		const auto result = sin(standard(0.0F, 1.0F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(std::sinh(1.0), 1e-6) );
	}
	{
		const auto result = sin(stand_in(0.0, 1.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(std::sinh(1.0), 1e-12) );
	}
}
