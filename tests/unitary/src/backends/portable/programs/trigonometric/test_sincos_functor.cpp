// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/sincos_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>
#include <utility>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"sincos_functor should return the sine first and the cosine second",
	"[sincos_functor]"
)
{
	const sincos_functor sincos;
	const double pi = std::acos(-1.0);

	CHECK( sincos(0.0) == std::make_pair(0.0, 1.0) );
	{
		const auto result = sincos(pi / 6.0);
		CHECK_THAT( result.first, WithinRel(0.5, 1e-14) );
		CHECK_THAT( result.second, WithinRel(std::sqrt(3.0) / 2.0, 1e-14) );
	}
	{
		const auto result = sincos(1.0F);
		CHECK_THAT( result.first, WithinRel(0.84147098F, 1e-6F) );
		CHECK_THAT( result.second, WithinRel(0.54030231F, 1e-6F) );
	}
	CHECK(
		std::is_same<
			decltype(sincos(1.0F)),
			std::pair<float, float>
		>::value
	);
}

TEST_CASE(
	"sincos_functor should give two NaN for an angle that is not finite",
	"[sincos_functor]"
)
{
	const sincos_functor sincos;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::isnan(sincos(infinity).first) );
	CHECK( std::isnan(sincos(infinity).second) );
	CHECK( std::isnan(sincos(nan).first) );
	CHECK( std::isnan(sincos(nan).second) );
}

TEST_CASE(
	"sincos_functor should take the sine and the cosine of a complex angle",
	"[sincos_functor]"
)
{
	const sincos_functor sincos;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// sin(i) = i sinh(1) and cos(i) = cosh(1)
	{
		const auto result = sincos(standard(0.0F, 1.0F));
		CHECK_THAT( result.first.real(), WithinAbs(0.0, 1e-6) );
		CHECK_THAT( result.first.imag(), WithinAbs(std::sinh(1.0), 1e-6) );
		CHECK_THAT( result.second.real(), WithinAbs(std::cosh(1.0), 1e-6) );
		CHECK_THAT( result.second.imag(), WithinAbs(0.0, 1e-6) );
	}
	{
		const auto result = sincos(stand_in(0.0, 1.0));
		CHECK_THAT( result.first.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.first.imag(), WithinAbs(std::sinh(1.0), 1e-12) );
		CHECK_THAT( result.second.real(), WithinAbs(std::cosh(1.0), 1e-12) );
		CHECK_THAT( result.second.imag(), WithinAbs(0.0, 1e-12) );
	}
}
