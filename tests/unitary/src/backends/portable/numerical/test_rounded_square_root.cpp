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
