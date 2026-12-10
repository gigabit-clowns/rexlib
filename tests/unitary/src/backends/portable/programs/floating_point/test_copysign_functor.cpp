// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/floating_point/copysign_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"copysign_functor should give a floating point element the sign of another",
	"[copysign_functor]"
)
{
	const copysign_functor copysign;

	CHECK( copysign(3.0, -1.0) == -3.0 );
	CHECK( copysign(-2.5F, 1.0F) == 2.5F );
	CHECK( copysign(-3.0, -7.0) == -3.0 );
	CHECK( copysign(4.0F, 0.5F) == 4.0F );
	CHECK( std::is_same<decltype(copysign(1.0F, 1.0F)), float>::value );
}

TEST_CASE(
	"copysign_functor should read the sign of a zero and of a NaN",
	"[copysign_functor]"
)
{
	const copysign_functor copysign;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto negative_nan = std::copysign(nan, -1.0);

	CHECK( copysign(3.0, -0.0) == -3.0 );
	CHECK( copysign(-3.0, 0.0) == 3.0 );
	CHECK( copysign(1.0, negative_nan) == -1.0 );
}

TEST_CASE(
	"copysign_functor should set the sign of a zero, of an infinity and of a "
	"NaN",
	"[copysign_functor]"
)
{
	const copysign_functor copysign;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::signbit(copysign(0.0, -1.0)) );
	CHECK( copysign(infinity, -1.0) == -infinity );
	CHECK( std::isnan(copysign(nan, -1.0)) );
	CHECK( std::signbit(copysign(nan, -1.0)) );
}
