# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_accumulator_buffers.cpp
		test_batch_loop.cpp
		test_claimed_loop.cpp
		test_elementwise_element_adaptor.cpp
		test_elementwise_loop.cpp
		test_layout_run_walk.cpp
		test_loop_schedule.cpp
		test_parallel_grain.cpp
		test_reduction_accumulators.cpp
		test_reduction_element_adaptor.cpp
		test_reduction_kernel_traits.cpp
		test_reduction_loop.cpp
		test_reduction_loop_runner.cpp
)

add_subdirectory(indices)
add_subdirectory(layouts)
add_subdirectory(strides)
