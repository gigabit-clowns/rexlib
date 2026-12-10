// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/atanh_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"atanh_functor should take the inverse hyperbolic tangent of a floating "
	"point element",
	"[atanh_functor]"
)
{
	const atanh_functor atanh;

	CHECK( atanh(0.0) == 0.0 );
	CHECK_THAT( atanh(0.5), WithinRel(0.5493061443340549, 1e-14) );
	CHECK_THAT( atanh(-0.5F), WithinRel(-0.54930614F, 1e-6F) );
	CHECK( std::is_same<decltype(atanh(1.0F)), float>::value );
}

TEST_CASE(
	"atanh_functor should give an infinity at one and a NaN beyond it",
	"[atanh_functor]"
)
{
	const atanh_functor atanh;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( atanh(1.0) == infinity );
	CHECK( atanh(-1.0) == -infinity );
	CHECK( std::isnan(atanh(2.0)) );
	CHECK( std::isnan(atanh(nan)) );
}

TEST_CASE(
	"atanh_functor should take the principal inverse hyperbolic tangent of a "
	"complex element",
	"[atanh_functor]"
)
{
	const atanh_functor atanh;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// atanh(i) = i pi / 4
	{
		const auto result = atanh(standard(0.0F, 1.0F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(pi / 4.0, 1e-6) );
	}
	{
		const auto result = atanh(stand_in(0.0, 1.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(pi / 4.0, 1e-12) );
	}
}
