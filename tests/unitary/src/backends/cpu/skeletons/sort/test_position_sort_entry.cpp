// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/sort/position_sort_entry.hpp>

#include <cstdint>
#include <type_traits>

using namespace rexlib::cpu;

TEST_CASE(
	"position_sort_entry should give the position of its element",
	"[position_sort_entry]"
)
{
	const position_sort_entry<float> entry(2.5F, 7);

	CHECK( entry.get_value() == 2.5F );
	CHECK( entry.get_result() == 7 );
	CHECK(
		std::is_same<decltype(entry.get_result()), std::int64_t>::value
	);
}

TEST_CASE(
	"position_sort_entry should be a zero at the first position when "
	"default constructed",
	"[position_sort_entry]"
)
{
	const position_sort_entry<int> entry{};

	CHECK( entry.get_value() == 0 );
	CHECK( entry.get_result() == 0 );
}
