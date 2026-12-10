// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/exp_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"exp_functor should raise the base of the natural logarithms to a floating "
	"point element",
	"[exp_functor]"
)
{
	const exp_functor exp;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( exp(0.0) == 1.0 );
	CHECK_THAT( exp(1.0), WithinRel(2.718281828459045, 1e-14) );
	CHECK_THAT( exp(-1.0F), WithinRel(0.36787944F, 1e-6F) );
	CHECK( exp(-infinity) == 0.0 );
	CHECK( exp(infinity) == infinity );
	CHECK( std::isnan(exp(nan)) );
	CHECK( std::is_same<decltype(exp(1.0F)), float>::value );
}

TEST_CASE(
	"exp_functor should raise the base of the natural logarithms to a complex "
	"element",
	"[exp_functor]"
)
{
	const exp_functor exp;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// Euler's identity.
	{
		const auto result = exp(standard(0.0F, static_cast<float>(pi)));
		CHECK_THAT( result.real(), WithinAbs(-1.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-6) );
	}
	{
		const auto result = exp(stand_in(0.0, pi));
		CHECK_THAT( result.real(), WithinAbs(-1.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-12) );
	}
}
