// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/bitwise/bitwise_and_functor.hpp>

#include <cstdint>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"bitwise_and_functor should keep the bits that are set in both integers",
	"[bitwise_and_functor]"
)
{
	const bitwise_and_functor bitwise_and;

	CHECK( bitwise_and(std::uint8_t(0xCC), std::uint8_t(0xAA)) == 0x88 );
	CHECK( bitwise_and(std::int8_t(-1), std::int8_t(-128)) == -128 );
	CHECK( bitwise_and(std::int32_t(0x0F0F), std::int32_t(0x00FF)) == 0x0F );
	CHECK( bitwise_and(std::int64_t(-1), std::int64_t(5)) == 5 );
}

TEST_CASE(
	"bitwise_and_functor should return an integer of the type of its operands",
	"[bitwise_and_functor]"
)
{
	const bitwise_and_functor bitwise_and;

	CHECK(
		std::is_same<
			decltype(bitwise_and(std::int8_t(1), std::int8_t(1))),
			std::int8_t
		>::value
	);
}

TEST_CASE(
	"bitwise_and_functor should be true for two booleans when both are",
	"[bitwise_and_functor]"
)
{
	const bitwise_and_functor bitwise_and;

	CHECK( bitwise_and(true, true) );
	CHECK_FALSE( bitwise_and(true, false) );
	CHECK_FALSE( bitwise_and(false, true) );
	CHECK_FALSE( bitwise_and(false, false) );
}
