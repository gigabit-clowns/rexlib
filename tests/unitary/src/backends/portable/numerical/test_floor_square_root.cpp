// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/floor_square_root.hpp>

#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"floor_square_root should give the root of a perfect square",
	"[floor_square_root]"
)
{
	CHECK( floor_square_root(0) == 0 );
	CHECK( floor_square_root(1) == 1 );
	CHECK( floor_square_root(144) == 12 );
	CHECK( floor_square_root(std::uint64_t(1) << 62) == std::uint64_t(1) << 31 );
}

TEST_CASE(
	"floor_square_root should round down",
	"[floor_square_root]"
)
{
	CHECK( floor_square_root(2) == 1 );
	CHECK( floor_square_root(3) == 1 );
	CHECK( floor_square_root(8) == 2 );
	CHECK( floor_square_root(143) == 11 );
}

TEST_CASE(
	"floor_square_root should be exact for every integer below 2^24",
	"[floor_square_root]"
)
{
	std::uint64_t root = 0;
	std::uint64_t mismatches = 0;
	for (std::uint64_t value = 0; value < (std::uint64_t(1) << 24); ++value)
	{
		if ((root + 1) * (root + 1) == value)
		{
			++root;
		}
		mismatches += floor_square_root(value) != root ? 1 : 0;
	}

	CHECK( mismatches == 0 );
}

TEST_CASE(
	"floor_square_root should be exact around every square below 2^34 and "
	"at the largest",
	"[floor_square_root]"
)
{
	std::uint64_t mismatches = 0;
	for (std::uint64_t root = 1; root <= (std::uint64_t(1) << 17); ++root)
	{
		const auto square = root * root;
		mismatches += floor_square_root(square) != root ? 1 : 0;
		mismatches += floor_square_root(square - 1) != root - 1 ? 1 : 0;
	}
	CHECK( mismatches == 0 );

	const std::uint64_t root = (std::uint64_t(1) << 31) - 1;
	CHECK( floor_square_root(root * root) == root );
	CHECK( floor_square_root(root * root - 1) == root - 1 );
	CHECK( floor_square_root((root + 1) * (root + 1) - 1) == root );
}

TEST_CASE(
	"floor_square_root should keep the type of its argument",
	"[floor_square_root]"
)
{
	CHECK( floor_square_root(std::uint8_t(200)) == std::uint8_t(14) );
	CHECK( floor_square_root(std::int16_t(30000)) == std::int16_t(173) );
}
