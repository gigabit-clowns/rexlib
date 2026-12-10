// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/tan_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"tan_functor should take the tangent of a floating point angle",
	"[tan_functor]"
)
{
	const tan_functor tan;
	const double pi = std::acos(-1.0);

	CHECK( tan(0.0) == 0.0 );
	CHECK_THAT( tan(pi / 4.0), WithinRel(1.0, 1e-14) );
	CHECK_THAT( tan(-pi / 4.0), WithinRel(-1.0, 1e-14) );
	CHECK_THAT( tan(1.0F), WithinRel(1.5574077F, 1e-6F) );
	CHECK( std::is_same<decltype(tan(1.0F)), float>::value );
}

TEST_CASE(
	"tan_functor should keep the sign of a zero and give a NaN for an angle "
	"that is not finite",
	"[tan_functor]"
)
{
	const tan_functor tan;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::signbit(tan(-0.0)) );
	CHECK( std::isnan(tan(infinity)) );
	CHECK( std::isnan(tan(nan)) );
}

TEST_CASE(
	"tan_functor should take the tangent of a complex angle",
	"[tan_functor]"
)
{
	const tan_functor tan;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// tan(i) = i tanh(1)
	{
		const auto result = tan(standard(0.0F, 1.0F));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(std::tanh(1.0), 1e-6) );
	}
	{
		const auto result = tan(stand_in(0.0, 1.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(std::tanh(1.0), 1e-12) );
	}
}
