# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_find_merge_split.cpp
		test_merge_sort.cpp
		test_merge_sorted.cpp
		test_position_sort_entry.cpp
		test_sort_entry_order.cpp
		test_sort_loop_functor.cpp
		test_sort_program_builder.cpp
		test_value_sort_entry.cpp
)
