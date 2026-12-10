# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		clip_launch_table.cu
		clip_program.cpp
		maximum_launch_table.cu
		maximum_program.cpp
		minimum_launch_table.cu
		minimum_program.cpp
		where_launch_table.cu
		where_program.cpp
)
