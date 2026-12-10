// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/acosh_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"acosh_functor should take the inverse hyperbolic cosine of a floating "
	"point element",
	"[acosh_functor]"
)
{
	const acosh_functor acosh;

	CHECK( acosh(1.0) == 0.0 );
	CHECK_THAT( acosh(2.0), WithinRel(1.3169578969248166, 1e-14) );
	CHECK_THAT( acosh(2.0F), WithinRel(1.3169579F, 1e-6F) );
	CHECK( std::is_same<decltype(acosh(1.0F)), float>::value );
}

TEST_CASE(
	"acosh_functor should give a NaN for a floating point element that is no "
	"hyperbolic cosine",
	"[acosh_functor]"
)
{
	const acosh_functor acosh;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( acosh(infinity) == infinity );
	CHECK( std::isnan(acosh(0.5)) );
	CHECK( std::isnan(acosh(-infinity)) );
	CHECK( std::isnan(acosh(nan)) );
}

TEST_CASE(
	"acosh_functor should take the principal inverse hyperbolic cosine of a "
	"complex element",
	"[acosh_functor]"
)
{
	const acosh_functor acosh;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// acosh(-1) = i pi
	{
		const auto result = acosh(standard(-1.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(pi, 1e-6) );
	}
	{
		const auto result = acosh(stand_in(-1.0, 0.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(pi, 1e-12) );
	}
}
