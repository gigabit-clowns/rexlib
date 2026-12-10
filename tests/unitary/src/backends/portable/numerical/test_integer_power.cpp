// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/integer_power.hpp>

#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"integer_power should raise an integer to a non-negative power",
	"[integer_power]"
)
{
	CHECK( integer_power(2, 10) == 1024 );
	CHECK( integer_power(-3, 3) == -27 );
	CHECK( integer_power(7, 1) == 7 );
	CHECK( integer_power(std::uint32_t(5), std::uint32_t(4)) == 625U );
}

TEST_CASE(
	"integer_power should give one for an exponent of zero",
	"[integer_power]"
)
{
	CHECK( integer_power(9, 0) == 1 );
	CHECK( integer_power(0, 0) == 1 );
	CHECK( integer_power(-4, 0) == 1 );
}

TEST_CASE(
	"integer_power should hold a power a double cannot represent",
	"[integer_power]"
)
{
	const std::int64_t expected = 4052555153018976267;

	CHECK( integer_power(std::int64_t(3), std::int64_t(39)) == expected );
}

TEST_CASE(
	"integer_power should wrap to the element type",
	"[integer_power]"
)
{
	CHECK( integer_power(std::uint8_t(2), std::uint8_t(8)) == 0 );
	CHECK( integer_power(std::uint8_t(3), std::uint8_t(6)) == 217 );
	CHECK( integer_power(std::uint16_t(255), std::uint16_t(3)) == 767 );
	CHECK( integer_power(std::int16_t(-255), std::int16_t(3)) == -767 );
	CHECK( integer_power(std::int64_t(3), std::int64_t(64)) != 0 );
	CHECK( integer_power(std::int32_t(2), std::int32_t(31)) < 0 );
	CHECK( integer_power(std::int32_t(2), std::int32_t(32)) == 0 );
}

TEST_CASE(
	"integer_power should truncate a power of a negative exponent towards "
	"zero",
	"[integer_power]"
)
{
	CHECK( integer_power(2, -1) == 0 );
	CHECK( integer_power(-5, -3) == 0 );
	CHECK( integer_power(1, -7) == 1 );
	CHECK( integer_power(-1, -2) == 1 );
	CHECK( integer_power(-1, -3) == -1 );
}
