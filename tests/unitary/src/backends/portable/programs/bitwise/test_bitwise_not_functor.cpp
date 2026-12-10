// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/bitwise/bitwise_not_functor.hpp>

#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"bitwise_not_functor should invert every bit of an integer",
	"[bitwise_not_functor]"
)
{
	const bitwise_not_functor bitwise_not;

	CHECK( bitwise_not(std::int8_t(0)) == -1 );
	CHECK( bitwise_not(std::int32_t(-1)) == 0 );
	CHECK( bitwise_not(std::int64_t(5)) == -6 );
	CHECK(
		bitwise_not(std::uint64_t(0))
			== std::numeric_limits<std::uint64_t>::max()
	);
}

TEST_CASE(
	"bitwise_not_functor should wrap an integer narrower than int to its type",
	"[bitwise_not_functor]"
)
{
	const bitwise_not_functor bitwise_not;

	CHECK( bitwise_not(std::uint8_t(0x0F)) == 0xF0 );
	CHECK( bitwise_not(std::uint16_t(0)) == 0xFFFF );
	CHECK(
		std::is_same<
			decltype(bitwise_not(std::uint8_t(0x0F))),
			std::uint8_t
		>::value
	);
}

TEST_CASE(
	"bitwise_not_functor should negate a boolean",
	"[bitwise_not_functor]"
)
{
	const bitwise_not_functor bitwise_not;

	CHECK_FALSE( bitwise_not(true) );
	CHECK( bitwise_not(false) );
}
