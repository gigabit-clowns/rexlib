// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/log2_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"log2_functor should take the binary logarithm of a floating point element",
	"[log2_functor]"
)
{
	const log2_functor log2;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( log2(1.0) == 0.0 );
	CHECK_THAT( log2(8.0), WithinRel(3.0, 1e-14) );
	CHECK_THAT( log2(0.25F), WithinRel(-2.0F, 1e-6F) );
	CHECK( log2(0.0) == -infinity );
	CHECK( log2(infinity) == infinity );
	CHECK( std::isnan(log2(-1.0)) );
	CHECK( std::isnan(log2(nan)) );
	CHECK( std::is_same<decltype(log2(1.0F)), float>::value );
}
