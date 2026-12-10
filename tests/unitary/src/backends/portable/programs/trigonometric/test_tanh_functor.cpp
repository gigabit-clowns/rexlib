// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/trigonometric/tanh_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"tanh_functor should take the hyperbolic tangent of a floating point "
	"element",
	"[tanh_functor]"
)
{
	const tanh_functor tanh;

	CHECK( tanh(0.0) == 0.0 );
	CHECK_THAT( tanh(1.0), WithinRel(0.7615941559557649, 1e-14) );
	CHECK_THAT( tanh(-1.0F), WithinRel(-0.76159416F, 1e-6F) );
	CHECK( std::is_same<decltype(tanh(1.0F)), float>::value );
}

TEST_CASE(
	"tanh_functor should keep the sign of a zero and tend to one at the "
	"infinities",
	"[tanh_functor]"
)
{
	const tanh_functor tanh;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::signbit(tanh(-0.0)) );
	CHECK( tanh(infinity) == 1.0 );
	CHECK( tanh(-infinity) == -1.0 );
	CHECK( std::isnan(tanh(nan)) );
}

TEST_CASE(
	"tanh_functor should take the hyperbolic tangent of a complex element",
	"[tanh_functor]"
)
{
	const tanh_functor tanh;
	const double pi = std::acos(-1.0);
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	{
		const auto result = tanh(standard(1.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(std::tanh(1.0), 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-6) );
	}
	{
		const auto result = tanh(stand_in(1.0, 0.0));
		CHECK_THAT( result.real(), WithinAbs(std::tanh(1.0), 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-12) );
	}
	// tanh(i pi / 4) = i
	{
		const auto result = tanh(stand_in(0.0, pi / 4.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(1.0, 1e-12) );
	}
}
