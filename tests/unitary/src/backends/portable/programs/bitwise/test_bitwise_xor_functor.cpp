// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/bitwise/bitwise_xor_functor.hpp>

#include <cstdint>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"bitwise_xor_functor should keep the bits that are set in exactly one "
	"integer",
	"[bitwise_xor_functor]"
)
{
	const bitwise_xor_functor bitwise_xor;

	CHECK( bitwise_xor(std::uint8_t(0xCC), std::uint8_t(0xAA)) == 0x66 );
	CHECK( bitwise_xor(std::int8_t(-1), std::int8_t(1)) == -2 );
	CHECK( bitwise_xor(std::int32_t(0x0FF0), std::int32_t(0x00FF)) == 0x0F0F );
	CHECK( bitwise_xor(std::int64_t(5), std::int64_t(5)) == 0 );
}

TEST_CASE(
	"bitwise_xor_functor should return an integer of the type of its operands",
	"[bitwise_xor_functor]"
)
{
	const bitwise_xor_functor bitwise_xor;

	CHECK(
		std::is_same<
			decltype(bitwise_xor(std::int16_t(1), std::int16_t(1))),
			std::int16_t
		>::value
	);
}

TEST_CASE(
	"bitwise_xor_functor should be true for two booleans when exactly one is",
	"[bitwise_xor_functor]"
)
{
	const bitwise_xor_functor bitwise_xor;

	CHECK_FALSE( bitwise_xor(true, true) );
	CHECK( bitwise_xor(true, false) );
	CHECK( bitwise_xor(false, true) );
	CHECK_FALSE( bitwise_xor(false, false) );
}
