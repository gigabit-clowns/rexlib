// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/sort/merge_sort.hpp>

#include <backends/cpu/config.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

using namespace rexlib::cpu;

namespace
{

// A key and a label. Only the key is compared.
using labelled_key = std::pair<int, int>;
using labelled_key_list = std::vector<labelled_key>;

bool has_smaller_key(const labelled_key &x, const labelled_key &y)
{
	return x.first < y.first;
}

enum class key_arrangement
{
	scattered,
	increasing,
	decreasing,
	equal
};

labelled_key_list make_entries(std::size_t count, key_arrangement arrangement)
{
	labelled_key_list result;
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto label = static_cast<int>(i);
		switch (arrangement)
		{
		case key_arrangement::scattered:
			// Few distinct keys, so that many tie.
			result.emplace_back((label * 37) % 23, label);
			break;
		case key_arrangement::increasing:
			result.emplace_back(label, label);
			break;
		case key_arrangement::decreasing:
			result.emplace_back(-label, label);
			break;
		case key_arrangement::equal:
			result.emplace_back(4, label);
			break;
		}
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"merge_sort should sort entries and keep those that tie in order",
	"[merge_sort]"
)
{
	const std::size_t run_size = REXLIB_MERGE_SORT_RUN_SIZE;
	const auto count = GENERATE_COPY(
		std::size_t(0),
		std::size_t(1),
		run_size,
		run_size + 1,
		2 * run_size + 1,
		std::size_t(1000)
	);
	const auto arrangement = GENERATE(
		key_arrangement::scattered,
		key_arrangement::increasing,
		key_arrangement::decreasing,
		key_arrangement::equal
	);
	const auto entries = make_entries(count, arrangement);
	auto expected = entries;
	std::stable_sort(expected.begin(), expected.end(), has_smaller_key);

	SECTION( "in place" )
	{
		auto sorted = entries;
		labelled_key_list spare(count);

		merge_sort(sorted.data(), spare.data(), count, has_smaller_key);

		CHECK( sorted == expected );
	}

	SECTION( "into another range" )
	{
		auto lost = entries;
		labelled_key_list sorted(count);

		merge_sort_into(lost.data(), sorted.data(), count, has_smaller_key);

		CHECK( sorted == expected );
	}
}
