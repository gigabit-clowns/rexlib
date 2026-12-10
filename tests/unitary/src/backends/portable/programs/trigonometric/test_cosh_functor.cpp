// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/cosh_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"cosh_functor should take the hyperbolic cosine of a floating point "
	"element",
	"[cosh_functor]"
)
{
	const cosh_functor cosh;

	CHECK( cosh(0.0) == 1.0 );
	CHECK_THAT( cosh(1.0), WithinRel(1.5430806348152437, 1e-14) );
	CHECK_THAT( cosh(-1.0F), WithinRel(1.5430806F, 1e-6F) );
	CHECK( std::is_same<decltype(cosh(1.0F)), float>::value );
}

TEST_CASE(
	"cosh_functor should give an infinity for either infinity and a NaN for a "
	"NaN",
	"[cosh_functor]"
)
{
	const cosh_functor cosh;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( cosh(infinity) == infinity );
	CHECK( cosh(-infinity) == infinity );
	CHECK( std::isnan(cosh(nan)) );
}

TEST_CASE(
	"cosh_functor should take the hyperbolic cosine of a complex element",
	"[cosh_functor]"
)
{
	const cosh_functor cosh;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	{
		const auto result = cosh(standard(1.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(std::cosh(1.0), 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-6) );
	}
	{
		const auto result = cosh(stand_in(1.0, 0.0));
		CHECK_THAT( result.real(), WithinAbs(std::cosh(1.0), 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-12) );
	}
	// cosh(i pi) = -1
	{
		const auto result = cosh(stand_in(0.0, pi));
		CHECK_THAT( result.real(), WithinAbs(-1.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-12) );
	}
}
