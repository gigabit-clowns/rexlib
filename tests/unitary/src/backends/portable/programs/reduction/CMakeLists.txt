# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_accumulate.cpp
		test_any_all_reducer.cpp
		test_arithmetic_reducer.cpp
		test_count_nonzero_reducer.cpp
		test_dot_reducer.cpp
		test_extremum_location_reducer.cpp
		test_extremum_reducer.cpp
		test_logsumexp_reducer.cpp
		test_mean_reducer.cpp
		test_product_reducer.cpp
		test_sum_reducer.cpp
		test_vecdot_reducer.cpp
)
