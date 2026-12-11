# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_boolean_lift.cpp
		test_extremum_locator_kernel.cpp
		test_fold_reduction_kernel.cpp
		test_logsumexp_kernel.cpp
		test_reducer_reduction_kernel.cpp
		test_reduction_counters.cpp
		test_reduction_program_builder.cpp
		test_sum_fold.cpp
)
