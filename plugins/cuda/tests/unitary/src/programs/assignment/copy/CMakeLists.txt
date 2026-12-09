# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		test_copy_launch_table.cpp
		test_copy_plan.cpp
		test_cuda_transfer_program_builder.cpp
)
