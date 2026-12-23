// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/truncated_division.hpp>

#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"truncated_div should round the quotient of integers towards zero",
	"[truncated_division]"
)
{
	CHECK( truncated_div(7, 3) == 2 );
	CHECK( truncated_div(-7, 3) == -2 );
	CHECK( truncated_div(7, -3) == -2 );
	CHECK( truncated_div(-7, -3) == 2 );
	CHECK( truncated_div(7, -1) == -7 );
	CHECK( truncated_div(std::uint8_t(200), std::uint8_t(7)) == 28 );
}

TEST_CASE(
	"truncated_mod should give the remainder the sign of the dividend",
	"[truncated_division]"
)
{
	CHECK( truncated_mod(7, 3) == 1 );
	CHECK( truncated_mod(-7, 3) == -1 );
	CHECK( truncated_mod(7, -3) == 1 );
	CHECK( truncated_mod(-7, -3) == -1 );
	CHECK( truncated_mod(7, -1) == 0 );
	CHECK( truncated_mod(std::uint8_t(200), std::uint8_t(7)) == 4 );
}

TEMPLATE_TEST_CASE(
	"truncated_div and truncated_mod should be zero for a divisor of zero",
	"[truncated_division]",
	char,
	std::int8_t,
	std::uint8_t,
	std::int16_t,
	std::uint16_t,
	std::int32_t,
	std::uint32_t,
	std::int64_t,
	std::uint64_t
)
{
	using limits = std::numeric_limits<TestType>;
	const TestType zero(0);

	CHECK( truncated_div(limits::lowest(), zero) == zero );
	CHECK( truncated_div(limits::max(), zero) == zero );
	CHECK( truncated_div(zero, zero) == zero );
	CHECK( truncated_mod(limits::lowest(), zero) == zero );
	CHECK( truncated_mod(limits::max(), zero) == zero );
	CHECK( truncated_mod(zero, zero) == zero );
}

TEMPLATE_TEST_CASE(
	"truncated_div should wrap the lowest integer divided by minus one, "
	"whose remainder should be zero",
	"[truncated_division]",
	std::int8_t,
	std::int16_t,
	std::int32_t,
	std::int64_t
)
{
	const auto lowest = std::numeric_limits<TestType>::lowest();
	const TestType minus_one(-1);

	CHECK( truncated_div(lowest, minus_one) == lowest );
	CHECK( truncated_mod(lowest, minus_one) == TestType(0) );
}

TEMPLATE_TEST_CASE(
	"truncated_div should take the greatest unsigned integer for a divisor "
	"like any other",
	"[truncated_division]",
	std::uint8_t,
	std::uint16_t,
	std::uint32_t,
	std::uint64_t
)
{
	const auto max = std::numeric_limits<TestType>::max();

	CHECK( truncated_div(max, max) == TestType(1) );
	CHECK( truncated_div(TestType(7), max) == TestType(0) );
	CHECK( truncated_mod(TestType(7), max) == TestType(7) );
}
