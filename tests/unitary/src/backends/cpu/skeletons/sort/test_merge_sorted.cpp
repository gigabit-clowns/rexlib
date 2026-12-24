// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/sort/merge_sorted.hpp>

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

labelled_key_list merge(
	const labelled_key_list &first,
	const labelled_key_list &second
)
{
	labelled_key_list result(
		first.size() + second.size(),
		labelled_key(-1, -1)
	);
	merge_sorted(
		first.data(),
		first.data() + first.size(),
		second.data(),
		second.data() + second.size(),
		result.data(),
		has_smaller_key
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"merge_sorted should merge two ranges, the first going first in a tie",
	"[merge_sorted]"
)
{
	const labelled_key_list first = { { 1, 0 }, { 3, 1 }, { 3, 2 }, { 8, 3 } };
	const labelled_key_list second = { { 0, 4 }, { 3, 5 }, { 4, 6 } };

	const labelled_key_list expected = {
		{ 0, 4 }, { 1, 0 }, { 3, 1 }, { 3, 2 }, { 3, 5 }, { 4, 6 }, { 8, 3 }
	};
	CHECK( merge(first, second) == expected );
}

TEST_CASE(
	"merge_sorted should join two ranges that are already in order",
	"[merge_sorted]"
)
{
	const labelled_key_list first = { { 1, 0 }, { 3, 1 } };
	const labelled_key_list second = { { 3, 2 }, { 3, 3 }, { 7, 4 } };

	const labelled_key_list expected = {
		{ 1, 0 }, { 3, 1 }, { 3, 2 }, { 3, 3 }, { 7, 4 }
	};
	CHECK( merge(first, second) == expected );
}

TEST_CASE(
	"merge_sorted should copy a range merged with an empty one",
	"[merge_sorted]"
)
{
	const labelled_key_list entries = { { 1, 0 }, { 3, 1 } };

	CHECK( merge(entries, {}) == entries );
	CHECK( merge({}, entries) == entries );
	CHECK( merge({}, {}).empty() );
}
