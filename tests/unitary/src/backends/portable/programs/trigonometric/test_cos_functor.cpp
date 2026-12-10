// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/cos_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"cos_functor should take the cosine of a floating point angle",
	"[cos_functor]"
)
{
	const cos_functor cos;
	const double pi = std::acos(-1.0);

	CHECK( cos(0.0) == 1.0 );
	CHECK_THAT( cos(pi), WithinRel(-1.0, 1e-14) );
	CHECK_THAT( cos(pi / 3.0), WithinRel(0.5, 1e-14) );
	CHECK_THAT( cos(-1.0F), WithinRel(0.54030231F, 1e-6F) );
	CHECK( std::is_same<decltype(cos(1.0F)), float>::value );
}

TEST_CASE(
	"cos_functor should give a NaN for an angle that is not finite",
	"[cos_functor]"
)
{
	const cos_functor cos;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::isnan(cos(infinity)) );
	CHECK( std::isnan(cos(-infinity)) );
	CHECK( std::isnan(cos(nan)) );
}

TEST_CASE(
	"cos_functor should take the cosine of a complex angle",
	"[cos_functor]"
)
{
	const cos_functor cos;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// cos(i) = cosh(1)
	{
		const auto result = cos(standard(0.0F, 1.0F));
		CHECK_THAT( result.real(), WithinAbs(std::cosh(1.0), 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-6) );
	}
	{
		const auto result = cos(stand_in(0.0, 1.0));
		CHECK_THAT( result.real(), WithinAbs(std::cosh(1.0), 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-12) );
	}
}
