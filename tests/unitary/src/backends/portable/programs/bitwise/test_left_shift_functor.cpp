// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/bitwise/left_shift_functor.hpp>

#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"left_shift_functor should move the bits of an integer towards the most "
	"significant one",
	"[left_shift_functor]"
)
{
	const left_shift_functor left_shift;

	CHECK( left_shift(std::uint8_t(1), std::uint8_t(7)) == 0x80 );
	CHECK( left_shift(std::int32_t(5), std::int32_t(0)) == 5 );
	CHECK( left_shift(std::int32_t(3), std::int32_t(4)) == 48 );
	CHECK(
		left_shift(std::uint64_t(1), std::uint64_t(63))
			== std::uint64_t(0x8000000000000000)
	);
}

TEST_CASE(
	"left_shift_functor should wrap an integer narrower than int to its type",
	"[left_shift_functor]"
)
{
	const left_shift_functor left_shift;

	CHECK( left_shift(std::uint8_t(0x81), std::uint8_t(1)) == 0x02 );
	CHECK( left_shift(std::int8_t(64), std::int8_t(1)) == -128 );
	CHECK(
		std::is_same<
			decltype(left_shift(std::uint8_t(1), std::uint8_t(1))),
			std::uint8_t
		>::value
	);
}

TEST_CASE(
	"left_shift_functor should shift a negative integer and into the sign bit",
	"[left_shift_functor]"
)
{
	const left_shift_functor left_shift;

	CHECK( left_shift(std::int8_t(-1), std::int8_t(1)) == -2 );
	CHECK( left_shift(std::int64_t(-3), std::int64_t(2)) == -12 );
	CHECK(
		left_shift(std::int32_t(1), std::int32_t(31))
			== std::numeric_limits<std::int32_t>::lowest()
	);
	CHECK(
		left_shift(std::int64_t(1), std::int64_t(63))
			== std::numeric_limits<std::int64_t>::lowest()
	);
	CHECK(
		left_shift(std::numeric_limits<std::int32_t>::max(), std::int32_t(1))
			== -2
	);
}
