// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/selection/clip_functor.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"clip_functor should limit an integer to an interval",
	"[clip_functor]"
)
{
	const clip_functor clip;

	CHECK( clip(5, 0, 3) == 3 );
	CHECK( clip(-5, 0, 3) == 0 );
	CHECK( clip(2, 0, 3) == 2 );
	CHECK(
		clip(std::uint8_t(250), std::uint8_t(10), std::uint8_t(200)) == 200
	);
	CHECK( clip(std::int64_t(-9), std::int64_t(-4), std::int64_t(4)) == -4 );
	CHECK(
		std::is_same<
			decltype(clip(std::int8_t(1), std::int8_t(0), std::int8_t(2))),
			std::int8_t
		>::value
	);
}

TEST_CASE(
	"clip_functor should limit a floating point element to an interval",
	"[clip_functor]"
)
{
	const clip_functor clip;
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( clip(2.5F, 0.0F, 1.0F) == 1.0F );
	CHECK( clip(-2.5, 0.0, 1.0) == 0.0 );
	CHECK( clip(0.5, 0.0, 1.0) == 0.5 );
	CHECK( clip(infinity, 0.0, 1.0) == 1.0 );
	CHECK( clip(0.5, -infinity, infinity) == 0.5 );
	CHECK( std::is_same<decltype(clip(1.0F, 0.0F, 2.0F)), float>::value );
}

TEST_CASE(
	"clip_functor should limit a boolean to an interval",
	"[clip_functor]"
)
{
	const clip_functor clip;

	CHECK( clip(false, true, true) );
	CHECK_FALSE( clip(true, false, false) );
	CHECK( clip(true, false, true) );
}

TEST_CASE(
	"clip_functor should give the upper bound when the bounds cross",
	"[clip_functor]"
)
{
	const clip_functor clip;

	CHECK( clip(5, 4, 2) == 2 );
	CHECK( clip(0, 4, 2) == 2 );
	CHECK( clip(3.0, 4.0, 2.0) == 2.0 );
}

TEST_CASE(
	"clip_functor should give a NaN when the element or either bound is one",
	"[clip_functor]"
)
{
	const clip_functor clip;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( std::isnan(clip(nan, 0.0, 1.0)) );
	CHECK( std::isnan(clip(0.5, nan, 1.0)) );
	CHECK( std::isnan(clip(0.5, 0.0, nan)) );
}
