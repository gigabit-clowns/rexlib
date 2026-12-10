// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/acos_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"acos_functor should take the inverse cosine of a floating point element",
	"[acos_functor]"
)
{
	const acos_functor acos;
	const double pi = std::acos(-1.0);

	CHECK( acos(1.0) == 0.0 );
	CHECK_THAT( acos(-1.0), WithinRel(pi, 1e-14) );
	CHECK_THAT( acos(0.5), WithinRel(pi / 3.0, 1e-14) );
	CHECK_THAT( acos(0.0F), WithinRel(1.5707964F, 1e-6F) );
	CHECK( std::is_same<decltype(acos(1.0F)), float>::value );
}

TEST_CASE(
	"acos_functor should give a NaN for a floating point element that is no "
	"cosine",
	"[acos_functor]"
)
{
	const acos_functor acos;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::isnan(acos(2.0)) );
	CHECK( std::isnan(acos(infinity)) );
	CHECK( std::isnan(acos(nan)) );
}

TEST_CASE(
	"acos_functor should take the principal inverse cosine of a complex "
	"element",
	"[acos_functor]"
)
{
	const acos_functor acos;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// acos(i) = pi / 2 - i asinh(1)
	{
		const auto result = acos(standard(0.0F, 1.0F));
		CHECK_THAT( result.real(), WithinAbs(pi / 2.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(-std::asinh(1.0), 1e-6) );
	}
	{
		const auto result = acos(stand_in(0.0, 1.0));
		CHECK_THAT( result.real(), WithinAbs(pi / 2.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(-std::asinh(1.0), 1e-12) );
	}
}
