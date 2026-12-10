// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/log1p_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"log1p_functor should take the natural logarithm of one plus a floating "
	"point element",
	"[log1p_functor]"
)
{
	const log1p_functor log1p;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( log1p(0.0) == 0.0 );
	CHECK( std::signbit(log1p(-0.0)) );
	CHECK_THAT( log1p(1.0), WithinRel(0.6931471805599453, 1e-14) );
	CHECK_THAT( log1p(1.0F), WithinRel(0.6931472F, 1e-6F) );
	CHECK( log1p(-1.0) == -infinity );
	CHECK( log1p(infinity) == infinity );
	CHECK( std::isnan(log1p(-2.0)) );
	CHECK( std::isnan(log1p(nan)) );
	CHECK( std::is_same<decltype(log1p(1.0F)), float>::value );
}

TEST_CASE(
	"log1p_functor should keep the digits of an element near zero",
	"[log1p_functor]"
)
{
	const log1p_functor log1p;

	// One plus the element, rounded, holds six of its digits here.
	CHECK_THAT( log1p(1e-10), WithinRel(9.9999999995e-11, 1e-14) );
}
