// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/bitwise/bitwise_or_functor.hpp>

#include <cstdint>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"bitwise_or_functor should keep the bits that are set in either integer",
	"[bitwise_or_functor]"
)
{
	const bitwise_or_functor bitwise_or;

	CHECK( bitwise_or(std::uint8_t(0xC0), std::uint8_t(0x03)) == 0xC3 );
	CHECK( bitwise_or(std::int8_t(-128), std::int8_t(1)) == -127 );
	CHECK( bitwise_or(std::int32_t(0x0F00), std::int32_t(0x00F0)) == 0x0FF0 );
	CHECK( bitwise_or(std::int64_t(0), std::int64_t(-1)) == -1 );
}

TEST_CASE(
	"bitwise_or_functor should return an integer of the type of its operands",
	"[bitwise_or_functor]"
)
{
	const bitwise_or_functor bitwise_or;

	CHECK(
		std::is_same<
			decltype(bitwise_or(std::uint16_t(1), std::uint16_t(1))),
			std::uint16_t
		>::value
	);
}

TEST_CASE(
	"bitwise_or_functor should be true for two booleans when either is",
	"[bitwise_or_functor]"
)
{
	const bitwise_or_functor bitwise_or;

	CHECK( bitwise_or(true, true) );
	CHECK( bitwise_or(true, false) );
	CHECK( bitwise_or(false, true) );
	CHECK_FALSE( bitwise_or(false, false) );
}
