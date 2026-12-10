// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/expm1_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"expm1_functor should raise the base of the natural logarithms to a "
	"floating point element and subtract one",
	"[expm1_functor]"
)
{
	const expm1_functor expm1;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( expm1(0.0) == 0.0 );
	CHECK( std::signbit(expm1(-0.0)) );
	CHECK_THAT( expm1(1.0), WithinRel(1.718281828459045, 1e-14) );
	CHECK_THAT( expm1(1.0F), WithinRel(1.7182818F, 1e-6F) );
	CHECK( expm1(-infinity) == -1.0 );
	CHECK( expm1(infinity) == infinity );
	CHECK( std::isnan(expm1(nan)) );
	CHECK( std::is_same<decltype(expm1(1.0F)), float>::value );
}

TEST_CASE(
	"expm1_functor should keep the digits of an element near zero",
	"[expm1_functor]"
)
{
	const expm1_functor expm1;

	// The exponential, rounded, then less one, holds eight digits here.
	CHECK_THAT( expm1(1e-10), WithinRel(1.00000000005e-10, 1e-14) );
}
