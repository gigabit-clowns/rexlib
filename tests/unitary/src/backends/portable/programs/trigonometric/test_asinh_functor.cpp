// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/asinh_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"asinh_functor should take the inverse hyperbolic sine of a floating point "
	"element",
	"[asinh_functor]"
)
{
	const asinh_functor asinh;

	CHECK( asinh(0.0) == 0.0 );
	CHECK_THAT( asinh(1.0), WithinRel(0.881373587019543, 1e-14) );
	CHECK_THAT( asinh(-1.0F), WithinRel(-0.88137359F, 1e-6F) );
	CHECK( std::is_same<decltype(asinh(1.0F)), float>::value );
}

TEST_CASE(
	"asinh_functor should keep the sign of a zero, the infinities and a NaN",
	"[asinh_functor]"
)
{
	const asinh_functor asinh;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::signbit(asinh(-0.0)) );
	CHECK( asinh(infinity) == infinity );
	CHECK( asinh(-infinity) == -infinity );
	CHECK( std::isnan(asinh(nan)) );
}

TEST_CASE(
	"asinh_functor should take the principal inverse hyperbolic sine of a "
	"complex element",
	"[asinh_functor]"
)
{
	const asinh_functor asinh;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// asinh(i / 2) = i asin(1 / 2)
	{
		const auto result = asinh(standard(0.0F, 0.5F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(pi / 6.0, 1e-6) );
	}
	{
		const auto result = asinh(stand_in(0.0, 0.5));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(pi / 6.0, 1e-12) );
	}
}
