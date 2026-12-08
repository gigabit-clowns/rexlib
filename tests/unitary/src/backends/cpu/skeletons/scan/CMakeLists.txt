# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_scan_kernel.cpp
		test_scan_layout_plan.cpp
		test_scan_loop_functor.cpp
		test_scan_program_builder.cpp
		test_scan_run.cpp
		test_scan_run_walk.cpp
)
