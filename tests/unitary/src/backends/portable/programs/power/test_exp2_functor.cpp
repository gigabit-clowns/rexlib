// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/exp2_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"exp2_functor should raise two to a floating point element",
	"[exp2_functor]"
)
{
	const exp2_functor exp2;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( exp2(0.0) == 1.0 );
	CHECK_THAT( exp2(3.0), WithinRel(8.0, 1e-14) );
	CHECK_THAT( exp2(-1.0F), WithinRel(0.5F, 1e-6F) );
	CHECK_THAT( exp2(0.5), WithinRel(1.4142135623730951, 1e-14) );
	CHECK( exp2(-infinity) == 0.0 );
	CHECK( exp2(infinity) == infinity );
	CHECK( std::isnan(exp2(nan)) );
	CHECK( std::is_same<decltype(exp2(1.0F)), float>::value );
}
