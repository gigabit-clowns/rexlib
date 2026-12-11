# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_amax_reducer.cpp
		test_amin_reducer.cpp
		test_any_all_reducer.cpp
		test_count_nonzero_reducer.cpp
		test_mean_reducer.cpp
		test_product_reducer.cpp
		test_sum_reducer.cpp
)
