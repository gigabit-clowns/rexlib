// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/sqrt_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;

TEST_CASE(
	"sqrt_functor should take the square root of a floating point element",
	"[sqrt_functor]"
)
{
	const sqrt_functor sqrt;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( sqrt(4.0) == 2.0 );
	CHECK( sqrt(2.25F) == 1.5F );
	CHECK( sqrt(0.0) == 0.0 );
	CHECK( std::signbit(sqrt(-0.0)) );
	CHECK( sqrt(infinity) == infinity );
	CHECK( std::isnan(sqrt(-1.0)) );
	CHECK( std::isnan(sqrt(nan)) );
	CHECK( std::is_same<decltype(sqrt(1.0F)), float>::value );
}

TEST_CASE(
	"sqrt_functor should take the principal square root of a complex element",
	"[sqrt_functor]"
)
{
	const sqrt_functor sqrt;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	{
		const auto result = sqrt(standard(-4.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(2.0, 1e-6) );
	}
	{
		const auto result = sqrt(stand_in(3.0, 4.0));
		CHECK_THAT( result.real(), WithinAbs(2.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(1.0, 1e-12) );
	}
}
