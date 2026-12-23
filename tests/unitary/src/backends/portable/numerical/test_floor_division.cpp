// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/floor_division.hpp>

#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"floor_div should round the quotient of signed integers down",
	"[floor_division]"
)
{
	CHECK( floor_div(7, 3) == 2 );
	CHECK( floor_div(-7, 3) == -3 );
	CHECK( floor_div(7, -3) == -3 );
	CHECK( floor_div(-7, -3) == 2 );
	CHECK( floor_div(-6, 3) == -2 );
}

TEST_CASE(
	"floor_div should divide unsigned integers as C does",
	"[floor_division]"
)
{
	CHECK( floor_div(std::uint8_t(200), std::uint8_t(7)) == 28 );
	CHECK( floor_div(std::uint32_t(7), std::uint32_t(3)) == 2U );
}

TEST_CASE(
	"floor_div should round the quotient of floating point elements down",
	"[floor_division]"
)
{
	CHECK( floor_div(7.0, 2.0) == 3.0 );
	CHECK( floor_div(-7.0, 2.0) == -4.0 );
	CHECK( floor_div(7.5F, -2.0F) == -4.0F );
}

TEST_CASE(
	"floor_mod should give the remainder of signed integers the sign of the "
	"divisor",
	"[floor_division]"
)
{
	CHECK( floor_mod(7, 3) == 1 );
	CHECK( floor_mod(-7, 3) == 2 );
	CHECK( floor_mod(7, -3) == -2 );
	CHECK( floor_mod(-7, -3) == -1 );
	CHECK( floor_mod(-6, 3) == 0 );
}

TEST_CASE(
	"floor_mod should take the remainder of unsigned integers as C does",
	"[floor_division]"
)
{
	CHECK( floor_mod(std::uint8_t(200), std::uint8_t(7)) == 4 );
}

TEST_CASE(
	"floor_mod should give the remainder of floating point elements the "
	"sign of the divisor",
	"[floor_division]"
)
{
	CHECK( floor_mod(7.5, 2.0) == 1.5 );
	CHECK( floor_mod(-7.5, 2.0) == 0.5 );
	CHECK( floor_mod(7.5F, -2.0F) == -0.5F );
}

TEST_CASE(
	"floor_div and floor_mod should reconstruct the dividend",
	"[floor_division]"
)
{
	for (int x = -9; x <= 9; ++x)
	{
		for (int y = -4; y <= 4; ++y)
		{
			if (y != 0)
			{
				CHECK( floor_div(x, y) * y + floor_mod(x, y) == x );
			}
		}
	}
}

TEST_CASE(
	"to_divisor_sign should add the divisor to a remainder of the other "
	"sign",
	"[floor_division]"
)
{
	CHECK( to_divisor_sign(-1, 3) == 2 );
	CHECK( to_divisor_sign(1, -3) == -2 );
	CHECK( to_divisor_sign(1, 3) == 1 );
	CHECK( to_divisor_sign(0, -3) == 0 );
}

TEST_CASE(
	"floor_div and floor_mod should be zero for an integer divisor of zero",
	"[floor_division]"
)
{
	CHECK( floor_div(7, 0) == 0 );
	CHECK( floor_div(-7, 0) == 0 );
	CHECK( floor_div(7U, 0U) == 0U );
	CHECK( floor_mod(7, 0) == 0 );
	CHECK( floor_mod(-7, 0) == 0 );
	CHECK( floor_mod(7U, 0U) == 0U );
}

TEST_CASE(
	"floor_div should wrap the lowest integer divided by minus one, whose "
	"remainder should be zero",
	"[floor_division]"
)
{
	const auto lowest = std::numeric_limits<std::int64_t>::lowest();

	CHECK( floor_div(lowest, std::int64_t(-1)) == lowest );
	CHECK( floor_mod(lowest, std::int64_t(-1)) == 0 );
}
