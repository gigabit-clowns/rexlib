// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/programs/preprocessing/standardize_background/standard_normal_run.hpp> // editorconfig-checker-disable-line

#include <rexlib/backends/portable/random/standard_normal.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib::cpu;
using rexlib::portable::standard_normal;
using Catch::Matchers::WithinULP;

namespace
{

REXLIB_CONST_CONSTEXPR std::uint64_t key = 91;

std::vector<double> draw(const std::vector<std::uint64_t> &counters)
{
	std::vector<double> values(counters.size());
	standard_normal_run()(
		key,
		counters.data(),
		counters.size(),
		values.data()
	);
	return values;
}

} // anonymous namespace

TEST_CASE(
	"standard_normal_run should draw the standard normal value of each "
	"counter",
	"[standard_normal_run]"
)
{
	// Pairs whole and broken, over more than a block.
	std::vector<std::uint64_t> counters = { 1, 2, 3, 6, 9, 10, 12, 13 };
	for (std::uint64_t i = 0; i < 200; ++i)
	{
		counters.push_back(101 + i);
	}

	const auto values = draw(counters);

	for (std::size_t i = 0; i < counters.size(); ++i)
	{
		INFO( "counter " << counters[i] );
		CHECK_THAT(
			values[i],
			WithinULP(standard_normal(key, counters[i]), 8)
		);
	}
}

TEST_CASE(
	"standard_normal_run should give a counter the same value in any run",
	"[standard_normal_run]"
)
{
	std::vector<std::uint64_t> counters;
	for (std::uint64_t i = 0; i < 150; ++i)
	{
		counters.push_back(i);
	}
	const auto values = draw(counters);

	for (std::size_t i = 0; i < counters.size(); ++i)
	{
		CHECK( draw({ counters[i] })[0] == values[i] );
	}
}
