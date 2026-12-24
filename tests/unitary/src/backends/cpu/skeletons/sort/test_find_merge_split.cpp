// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/sort/find_merge_split.hpp>

#include <cstddef>
#include <functional>
#include <vector>

using namespace rexlib::cpu;

TEST_CASE(
	"find_merge_split should count the entries a merge takes from its first "
	"range",
	"[find_merge_split]"
)
{
	// Merged, the ranges are 0 1 3 3 3 4 8, of which the first gives the
	// entries 1 3 3 8, the threes before that of the second.
	const std::vector<int> first = { 1, 3, 3, 8 };
	const std::vector<int> second = { 0, 3, 4 };

	std::vector<std::size_t> splits;
	for (std::size_t merged_count = 0; merged_count <= 7; ++merged_count)
	{
		splits.push_back(
			find_merge_split(
				first.data(),
				first.size(),
				second.data(),
				second.size(),
				merged_count,
				std::less<int>()
			)
		);
	}

	CHECK( splits == std::vector<std::size_t>{ 0, 0, 1, 2, 3, 3, 3, 4 } );
}

TEST_CASE(
	"find_merge_split should take from the only range that has entries",
	"[find_merge_split]"
)
{
	const std::vector<int> entries = { 2, 2, 5 };
	const auto merged_count =
		GENERATE(std::size_t(0), std::size_t(1), std::size_t(3));

	const auto from_first = find_merge_split(
		entries.data(),
		entries.size(),
		entries.data(),
		0,
		merged_count,
		std::less<int>()
	);
	const auto from_second = find_merge_split(
		entries.data(),
		0,
		entries.data(),
		entries.size(),
		merged_count,
		std::less<int>()
	);

	CHECK( from_first == merged_count );
	CHECK( from_second == 0 );
}
