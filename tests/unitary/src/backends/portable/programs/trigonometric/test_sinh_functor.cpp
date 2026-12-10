// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/sinh_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"sinh_functor should take the hyperbolic sine of a floating point element",
	"[sinh_functor]"
)
{
	const sinh_functor sinh;

	CHECK( sinh(0.0) == 0.0 );
	CHECK_THAT( sinh(1.0), WithinRel(1.1752011936438014, 1e-14) );
	CHECK_THAT( sinh(-1.0F), WithinRel(-1.1752012F, 1e-6F) );
	CHECK( std::is_same<decltype(sinh(1.0F)), float>::value );
}

TEST_CASE(
	"sinh_functor should keep the sign of a zero, the infinities and a NaN",
	"[sinh_functor]"
)
{
	const sinh_functor sinh;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::signbit(sinh(-0.0)) );
	CHECK( sinh(infinity) == infinity );
	CHECK( sinh(-infinity) == -infinity );
	CHECK( std::isnan(sinh(nan)) );
}

TEST_CASE(
	"sinh_functor should take the hyperbolic sine of a complex element",
	"[sinh_functor]"
)
{
	const sinh_functor sinh;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	{
		const auto result = sinh(standard(1.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(std::sinh(1.0), 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-6) );
	}
	{
		const auto result = sinh(stand_in(1.0, 0.0));
		CHECK_THAT( result.real(), WithinAbs(std::sinh(1.0), 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-12) );
	}
	// sinh(i pi / 2) = i
	{
		const auto result = sinh(stand_in(0.0, pi / 2.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(1.0, 1e-12) );
	}
}
