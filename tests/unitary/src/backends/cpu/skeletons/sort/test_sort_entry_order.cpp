// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/sort/sort_entry_order.hpp>

#include <backends/cpu/skeletons/sort/position_sort_entry.hpp>

using namespace rexlib::cpu;

namespace
{

// Orders values by their distance to a centre.
struct nearer_first
{
	int centre;

	bool branchless(int x, int y) const noexcept
	{
		return (x - centre) * (x - centre) < (y - centre) * (y - centre);
	}
};

} // anonymous namespace

TEST_CASE(
	"sort_entry_order should order entries by their values alone",
	"[sort_entry_order]"
)
{
	using entry_type = position_sort_entry<int>;
	const sort_entry_order<nearer_first> order(nearer_first{ 10 });

	CHECK( order(entry_type(11, 5), entry_type(3, 0)) );
	CHECK_FALSE( order(entry_type(3, 0), entry_type(11, 5)) );
	CHECK_FALSE( order(entry_type(9, 0), entry_type(11, 5)) );
	CHECK_FALSE( order(entry_type(11, 5), entry_type(9, 0)) );
}
