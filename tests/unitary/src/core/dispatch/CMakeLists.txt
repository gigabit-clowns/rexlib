# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_batched_core_layout_plan.cpp
		test_core_contraction.cpp
		test_eager_dispatcher.cpp
		test_execute.cpp
		test_execution_context.cpp
		test_launch.cpp
		test_lookup_layout_plan.cpp
		test_operand_descriptor.cpp
		test_output_core_frame.cpp
		test_program_builder_registration.cpp
		test_program_builder_registry.cpp
		test_program_cache.cpp
		test_program_service.cpp
		test_reduce_map_layout_plan.cpp
		test_reduction_counter.cpp
		test_reduction_layout_plan.cpp
		test_roll_layout_plan.cpp
		test_rule_program_builder.cpp
		test_scan_layout_plan.cpp
		test_slice_insertion_layout_plan.cpp
		test_slice_matching_layout_plan.cpp
		test_typed_program_cache_key.cpp
)
