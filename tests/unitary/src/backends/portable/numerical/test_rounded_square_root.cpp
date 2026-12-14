// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/rounded_square_root.hpp>

#include <cstddef>
#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"rounded_square_root should give the root of a perfect square",
	"[rounded_square_root]"
)
{
	CHECK( rounded_square_root(0) == 0 );
	CHECK( rounded_square_root(1) == 1 );
	CHECK( rounded_square_root(144) == 12 );
	CHECK( rounded_square_root(std::size_t(1) << 40) == std::size_t(1) << 20 );
}

TEST_CASE(
	"rounded_square_root should round to the nearest integer",
	"[rounded_square_root]"
)
{
	CHECK( rounded_square_root(2) == 1 );
	CHECK( rounded_square_root(3) == 2 );
	CHECK( rounded_square_root(6) == 2 );
	CHECK( rounded_square_root(7) == 3 );
	CHECK( rounded_square_root(12) == 3 );
	CHECK( rounded_square_root(13) == 4 );
}

TEST_CASE(
	"rounded_square_root should change between s (s + 1) and its successor",
	"[rounded_square_root]"
)
{
	for (std::int64_t root = 1; root < 3000; ++root)
	{
		const auto last = root * (root + 1);

		CHECK( rounded_square_root(last) == root );
		CHECK( rounded_square_root(last + 1) == root + 1 );
	}
}

TEST_CASE(
	"rounded_square_root should be exact where a double is not",
	"[rounded_square_root]"
)
{
	const std::int64_t root = (std::int64_t(1) << 31) - 3;
	const auto last = root * (root + 1);

	CHECK( rounded_square_root(last) == root );
	CHECK( rounded_square_root(last + 1) == root + 1 );
	const auto largest = std::int64_t(1) << 62;
	CHECK( rounded_square_root(largest) == std::int64_t(1) << 31 );
}

TEST_CASE(
	"rounded_square_root should keep the type of its argument",
	"[rounded_square_root]"
)
{
	CHECK( rounded_square_root(std::uint8_t(200)) == std::uint8_t(14) );
	CHECK( rounded_square_root(std::int16_t(30000)) == std::int16_t(173) );
}

TEST_CASE(
	"rounded_square_root should be exact for every integer below 2^24",
	"[rounded_square_root]"
)
{
	// The root changes after s (s + 1), so a walk keeps the reference.
	std::uint64_t root = 0;
	std::uint64_t mismatches = 0;
	for (std::uint64_t value = 0; value < (std::uint64_t(1) << 24); ++value)
	{
		if (value > root * (root + 1))
		{
			++root;
		}
		mismatches += rounded_square_root(value) != root ? 1 : 0;
	}

	CHECK( mismatches == 0 );
}

TEST_CASE(
	"rounded_square_root should be exact around every change below 2^34",
	"[rounded_square_root]"
)
{
	// Every root up to 2^17 crosses 2^32, where the estimate changes from
	// single to double precision.
	std::uint64_t mismatches = 0;
	for (std::uint64_t root = 1; root <= (std::uint64_t(1) << 17); ++root)
	{
		const auto first = root * (root - 1) + 1;
		const auto last = root * (root + 1);
		mismatches += rounded_square_root(first) != root ? 1 : 0;
		mismatches += rounded_square_root(first - 1) != root - 1 ? 1 : 0;
		mismatches += rounded_square_root(last) != root ? 1 : 0;
		mismatches += rounded_square_root(last + 1) != root + 1 ? 1 : 0;
	}

	CHECK( mismatches == 0 );
}

TEST_CASE(
	"rounded_square_root should be exact on both sides of 2^32",
	"[rounded_square_root]"
)
{
	const auto boundary = std::uint64_t(1) << 32;
	for (auto value = boundary - 3; value <= boundary + 3; ++value)
	{
		const auto root = rounded_square_root(value);
		CHECK( root * (root - 1) < value );
		CHECK( value <= root * (root + 1) );
	}
}
