// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/atan_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"atan_functor should take the inverse tangent of a floating point element",
	"[atan_functor]"
)
{
	const atan_functor atan;
	const double pi = std::acos(-1.0);

	CHECK( atan(0.0) == 0.0 );
	CHECK_THAT( atan(1.0), WithinRel(pi / 4.0, 1e-14) );
	CHECK_THAT( atan(-1.0), WithinRel(-pi / 4.0, 1e-14) );
	CHECK_THAT( atan(1.0F), WithinRel(0.78539816F, 1e-6F) );
	CHECK( std::is_same<decltype(atan(1.0F)), float>::value );
}

TEST_CASE(
	"atan_functor should give a quarter of a turn for an infinity and a NaN "
	"for a NaN",
	"[atan_functor]"
)
{
	const atan_functor atan;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	const double pi = std::acos(-1.0);

	CHECK_THAT( atan(infinity), WithinRel(pi / 2.0, 1e-14) );
	CHECK_THAT( atan(-infinity), WithinRel(-pi / 2.0, 1e-14) );
	CHECK( std::isnan(atan(nan)) );
}

TEST_CASE(
	"atan_functor should take the principal inverse tangent of a complex "
	"element",
	"[atan_functor]"
)
{
	const atan_functor atan;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// atan(i / 2) = i atanh(1 / 2)
	{
		const auto result = atan(standard(0.0F, 0.5F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(std::atanh(0.5), 1e-6) );
	}
	{
		const auto result = atan(stand_in(0.0, 0.5));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(std::atanh(0.5), 1e-12) );
	}
}
