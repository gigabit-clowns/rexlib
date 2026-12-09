# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		copy_launch_table.cu
		copy_plan.cpp
		copy_program.cpp
		cuda_transfer_program_builder.cpp
)
