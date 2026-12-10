# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		ceil_launch_table.cu
		ceil_program.cpp
		floor_launch_table.cu
		floor_program.cpp
		round_launch_table.cu
		round_program.cpp
		trunc_launch_table.cu
		trunc_program.cpp
)
