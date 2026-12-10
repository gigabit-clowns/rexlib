// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/asin_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"asin_functor should take the inverse sine of a floating point element",
	"[asin_functor]"
)
{
	const asin_functor asin;
	const double pi = std::acos(-1.0);

	CHECK( asin(0.0) == 0.0 );
	CHECK_THAT( asin(1.0), WithinRel(pi / 2.0, 1e-14) );
	CHECK_THAT( asin(-0.5), WithinRel(-pi / 6.0, 1e-14) );
	CHECK_THAT( asin(0.5F), WithinRel(0.52359878F, 1e-6F) );
	CHECK( std::is_same<decltype(asin(1.0F)), float>::value );
}

TEST_CASE(
	"asin_functor should give a NaN for a floating point element that is no "
	"sine",
	"[asin_functor]"
)
{
	const asin_functor asin;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::isnan(asin(2.0)) );
	CHECK( std::isnan(asin(-infinity)) );
	CHECK( std::isnan(asin(nan)) );
}

TEST_CASE(
	"asin_functor should take the principal inverse sine of a complex element",
	"[asin_functor]"
)
{
	const asin_functor asin;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// asin(i) = i asinh(1)
	{
		const auto result = asin(standard(0.0F, 1.0F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(std::asinh(1.0), 1e-6) );
	}
	{
		const auto result = asin(stand_in(0.0, 1.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(std::asinh(1.0), 1e-12) );
	}
}
