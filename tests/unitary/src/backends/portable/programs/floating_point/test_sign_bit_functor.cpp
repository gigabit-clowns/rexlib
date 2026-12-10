// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/floating_point/sign_bit_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"sign_bit_functor should be true for a negative floating point element",
	"[sign_bit_functor]"
)
{
	const sign_bit_functor sign_bit;
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( sign_bit(-1.5) );
	CHECK( sign_bit(-infinity) );
	CHECK( sign_bit(std::numeric_limits<float>::lowest()) );
	CHECK_FALSE( sign_bit(1.5F) );
	CHECK_FALSE( sign_bit(infinity) );
	CHECK( std::is_same<decltype(sign_bit(1.5F)), bool>::value );
}

TEST_CASE(
	"sign_bit_functor should read the sign of a zero and of a NaN",
	"[sign_bit_functor]"
)
{
	const sign_bit_functor sign_bit;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( sign_bit(-0.0) );
	CHECK_FALSE( sign_bit(0.0) );
	CHECK( sign_bit(std::copysign(nan, -1.0)) );
	CHECK_FALSE( sign_bit(std::copysign(nan, 1.0)) );
}
