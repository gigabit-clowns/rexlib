# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-core-obj
	PRIVATE
		core_contraction.cpp
		dispatcher.cpp
		eager_dispatcher.cpp
		execute.cpp
		execution_context.cpp
		launch.cpp
		batched_core_layout_plan.cpp
		lookup_layout_plan.cpp
		operand_descriptor.cpp
		program_builder.cpp
		program_cache.cpp
		program_cache_key.cpp
		program_service.cpp
		reduce_map_layout_plan.cpp
		scan_layout_plan.cpp
		reduction_counter.cpp
		reduction_layout_plan.cpp
		roll_axis_shift.cpp
		roll_layout_plan.cpp
		slice_insertion_layout_plan.cpp
		slice_matching_layout_plan.cpp
)
