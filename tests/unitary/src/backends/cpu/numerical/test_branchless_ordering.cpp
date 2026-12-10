// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/numerical/branchless_ordering.hpp>

#include <rexlib/backends/portable/numerical/ordering.hpp>

#include <array>
#include <cstdint>
#include <limits>

using namespace rexlib;
using namespace rexlib::cpu;
using rexlib::portable::exceeds;

namespace
{

const float not_a_number = std::numeric_limits<float>::quiet_NaN();

} // anonymous namespace

TEST_CASE(
	"exceeds_branchless answers as exceeds does",
	"[branchless_ordering]"
)
{
	const float infinite = std::numeric_limits<float>::infinity();
	const std::array<float, 8> floats = {{
		not_a_number, -infinite, -1.5F, -0.0F, 0.0F, 2.0F, 2.5F, infinite
	}};
	for (const auto x : floats)
	{
		for (const auto y : floats)
		{
			INFO( x << " against " << y );
			CHECK( exceeds_branchless(x, y) == exceeds(x, y) );
			CHECK(
				exceeds_branchless(
					static_cast<double>(x),
					static_cast<double>(y)
				) == exceeds(static_cast<double>(x), static_cast<double>(y))
			);
		}
	}

	const std::array<std::int32_t, 4> integers = {{ -7, 0, 3, 3000 }};
	for (const auto x : integers)
	{
		for (const auto y : integers)
		{
			INFO( x << " against " << y );
			CHECK( exceeds_branchless(x, y) == exceeds(x, y) );
		}
	}

	CHECK( exceeds_branchless(std::uint8_t(200), std::uint8_t(3)) );
	CHECK_FALSE( exceeds_branchless(std::uint8_t(3), std::uint8_t(200)) );
	CHECK( exceeds_branchless(true, false) );
	CHECK_FALSE( exceeds_branchless(false, true) );
	CHECK_FALSE( exceeds_branchless(true, true) );
	CHECK_FALSE( exceeds_branchless(false, false) );
}
