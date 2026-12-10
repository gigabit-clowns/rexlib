# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		equal_launch_table.cu
		equal_program.cpp
		greater_launch_table.cu
		greater_program.cpp
		greater_equal_launch_table.cu
		greater_equal_program.cpp
		less_launch_table.cu
		less_program.cpp
		less_equal_launch_table.cu
		less_equal_program.cpp
		not_equal_launch_table.cu
		not_equal_program.cpp
)
