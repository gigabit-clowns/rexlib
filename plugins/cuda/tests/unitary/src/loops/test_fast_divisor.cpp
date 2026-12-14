// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/fast_divisor.hpp>

#include <cstdint>
#include <initializer_list>
#include <limits>
#include <random>
#include <vector>

using namespace rexlib;

namespace
{

/// The numbers next to the multiples of a divisor near some points of the
/// range, and the largest ones.
std::vector<std::uint32_t> list_edges(std::uint32_t divisor)
{
	const auto maximum = std::numeric_limits<std::uint32_t>::max();
	std::vector<std::uint32_t> result = { 0, 1, maximum, maximum - 1 };
	for (const std::uint64_t point : {
		std::uint64_t(divisor),
		std::uint64_t(1) << 16,
		std::uint64_t(1) << 24,
		std::uint64_t(1) << 31,
		std::uint64_t(maximum),
	})
	{
		const auto multiple = point / divisor * divisor;
		for (const auto offset : { -1, 0, 1 })
		{
			const auto number = std::int64_t(multiple) + offset;
			if (number >= 0 && number <= std::int64_t(maximum))
			{
				result.push_back(static_cast<std::uint32_t>(number));
			}
		}
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"a fast_divisor should divide by one by default",
	"[fast_divisor]"
)
{
	const cuda::fast_divisor divisor;
	CHECK( divisor.get_divisor() == 1 );
	CHECK( divisor.divide(0) == 0 );
	CHECK( divisor.divide(12345) == 12345 );
	CHECK(
		divisor.divide(std::numeric_limits<std::uint32_t>::max()) ==
		std::numeric_limits<std::uint32_t>::max()
	);
}

TEST_CASE(
	"a fast_divisor should hold a divisor of zero",
	"[fast_divisor]"
)
{
	CHECK( cuda::fast_divisor(0).get_divisor() == 0 );
}

TEST_CASE(
	"a fast_divisor should round down as a division does, over the whole "
	"range of numbers and divisors",
	"[fast_divisor]"
)
{
	const auto maximum = std::numeric_limits<std::uint32_t>::max();
	std::vector<std::uint32_t> divisors;
	for (std::uint32_t d = 1; d <= 300; ++d)
	{
		divisors.push_back(d);
	}
	for (std::uint32_t shift = 9; shift < 32; ++shift)
	{
		const auto power = std::uint32_t(1) << shift;
		divisors.insert(divisors.end(), { power - 1, power, power + 1 });
	}
	divisors.insert(
		divisors.end(),
		{ 2049, 33024, 2098176, maximum - 1, maximum }
	);

	std::mt19937 engine(7);
	std::uniform_int_distribution<std::uint32_t> draw(0, maximum);
	for (const auto d : divisors)
	{
		INFO( d );
		const cuda::fast_divisor divisor(d);
		CHECK( divisor.get_divisor() == d );
		auto numbers = list_edges(d);
		for (int i = 0; i < 2000; ++i)
		{
			numbers.push_back(draw(engine));
		}
		std::size_t wrong = 0;
		for (const auto number : numbers)
		{
			wrong += divisor.divide(number) != number / d ? 1 : 0;
		}
		CHECK( wrong == 0 );
	}
}
