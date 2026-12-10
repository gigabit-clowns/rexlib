// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/log10_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"log10_functor should take the decimal logarithm of a floating point "
	"element",
	"[log10_functor]"
)
{
	const log10_functor log10;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( log10(1.0) == 0.0 );
	CHECK_THAT( log10(1000.0), WithinRel(3.0, 1e-14) );
	CHECK_THAT( log10(0.01F), WithinRel(-2.0F, 1e-6F) );
	CHECK( log10(0.0) == -infinity );
	CHECK( log10(infinity) == infinity );
	CHECK( std::isnan(log10(-1.0)) );
	CHECK( std::isnan(log10(nan)) );
	CHECK( std::is_same<decltype(log10(1.0F)), float>::value );
}

TEST_CASE(
	"log10_functor should take the principal decimal logarithm of a complex "
	"element",
	"[log10_functor]"
)
{
	const log10_functor log10;
	const double pi = std::acos(-1.0);
	const double argument = pi / 2.0 / std::log(10.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	{
		const auto result = log10(standard(100.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(2.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-6) );
	}
	// log10(10i) = 1 + i (pi / 2) / ln(10)
	{
		const auto result = log10(stand_in(0.0, 10.0));
		CHECK_THAT( result.real(), WithinAbs(1.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(argument, 1e-12) );
	}
}
