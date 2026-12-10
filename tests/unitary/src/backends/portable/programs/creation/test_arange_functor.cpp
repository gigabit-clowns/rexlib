// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/creation/arange_functor.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"arange_functor should give the start at the first position",
	"[arange_functor]"
)
{
	CHECK( arange_functor<std::int32_t>(3, 2)(0) == 3 );
	CHECK( arange_functor<std::uint8_t>(200, 7)(0) == 200 );
	CHECK( arange_functor<float>(0.5F, 0.25F)(0) == 0.5F );
	CHECK( arange_functor<double>(-1.5, 100.0)(0) == -1.5 );
}

TEST_CASE(
	"arange_functor should add the step once per position",
	"[arange_functor]"
)
{
	const arange_functor<std::int32_t> rising(3, 2);
	const arange_functor<std::int64_t> falling(10, -4);

	CHECK( rising(1) == 5 );
	CHECK( rising(4) == 11 );
	CHECK( falling(1) == 6 );
	CHECK( falling(5) == -10 );
	CHECK( arange_functor<float>(0.5F, 0.25F)(3) == 1.25F );
	CHECK( arange_functor<double>(1.0, -0.5)(6) == -2.0 );
	CHECK( std::is_same<decltype(rising(0)), std::int32_t>::value );
	CHECK(
		std::is_same<
			decltype(arange_functor<float>(0.0F, 1.0F)(0)),
			float
		>::value
	);
}

TEST_CASE(
	"arange_functor should wrap an integer that leaves its type",
	"[arange_functor]"
)
{
	const auto max32 = std::numeric_limits<std::int32_t>::max();
	const auto min32 = std::numeric_limits<std::int32_t>::min();
	const auto max64 = std::numeric_limits<std::int64_t>::max();
	const auto min64 = std::numeric_limits<std::int64_t>::min();

	SECTION( "in the sum" )
	{
		CHECK( arange_functor<std::int32_t>(max32, 1)(1) == min32 );
		CHECK( arange_functor<std::int64_t>(max64, 1)(1) == min64 );
		CHECK( arange_functor<std::int32_t>(min32, -1)(1) == max32 );
		CHECK( arange_functor<std::uint8_t>(250, 3)(2) == 0 );
	}

	SECTION( "in the product" )
	{
		CHECK( arange_functor<std::int32_t>(0, max32)(2) == -2 );
		CHECK( arange_functor<std::int64_t>(0, max64)(2) == -2 );
		CHECK( arange_functor<std::uint16_t>(0, 65535)(65535) == 1 );
	}

	SECTION( "in the position" )
	{
		CHECK( arange_functor<std::int8_t>(0, 1)(300) == 44 );
		CHECK( arange_functor<std::uint8_t>(0, 1)(256) == 0 );
	}
}
