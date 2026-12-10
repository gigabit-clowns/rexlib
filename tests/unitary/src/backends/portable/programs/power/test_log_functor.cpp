// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/log_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"log_functor should take the natural logarithm of a floating point element",
	"[log_functor]"
)
{
	const log_functor log;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( log(1.0) == 0.0 );
	CHECK_THAT( log(2.718281828459045), WithinRel(1.0, 1e-14) );
	CHECK_THAT( log(10.0F), WithinRel(2.3025851F, 1e-6F) );
	CHECK( log(0.0) == -infinity );
	CHECK( log(infinity) == infinity );
	CHECK( std::isnan(log(-1.0)) );
	CHECK( std::isnan(log(nan)) );
	CHECK( std::is_same<decltype(log(1.0F)), float>::value );
}

TEST_CASE(
	"log_functor should take the principal logarithm of a complex element",
	"[log_functor]"
)
{
	const log_functor log;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	{
		const auto result = log(standard(-1.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(pi, 1e-6) );
	}
	{
		const auto result = log(stand_in(0.0, 1.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(pi / 2.0, 1e-12) );
	}
}
