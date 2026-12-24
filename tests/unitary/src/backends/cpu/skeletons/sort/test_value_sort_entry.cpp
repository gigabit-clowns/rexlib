// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/sort/value_sort_entry.hpp>

#include <type_traits>

using namespace rexlib::cpu;

TEST_CASE(
	"value_sort_entry should give the value of its element",
	"[value_sort_entry]"
)
{
	const value_sort_entry<float> entry(2.5F, 7);

	CHECK( entry.get_value() == 2.5F );
	CHECK( entry.get_result() == 2.5F );
	CHECK( std::is_same<decltype(entry.get_result()), float>::value );
}

TEST_CASE(
	"value_sort_entry should be a zero when default constructed",
	"[value_sort_entry]"
)
{
	const value_sort_entry<int> entry{};

	CHECK( entry.get_value() == 0 );
	CHECK( entry.get_result() == 0 );
}
