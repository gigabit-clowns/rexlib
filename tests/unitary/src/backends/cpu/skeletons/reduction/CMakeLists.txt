# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_exponential_sum_kernel_factory.cpp
		test_exponential_sum_run_kernel.cpp
		test_reducer_reduction_kernel.cpp
		test_reduction_counters.cpp
		test_reduction_program_builder.cpp
)
