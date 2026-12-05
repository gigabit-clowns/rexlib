# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_batched_core_layout_plan.cpp
		test_batched_core_loop_functor.cpp
		test_batched_core_program_builder.cpp
		test_core_map_kernel.cpp
		test_core_map_kernel_factory.cpp
		test_core_reduce_map_kernel.cpp
		test_core_reduce_map_kernel_factory.cpp
		test_core_reduction_layout_plan.cpp
		test_own_core.cpp
)
