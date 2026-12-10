# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		arange_launch_table.cu
		arange_program.cpp
		linspace_launch_table.cu
		linspace_program.cpp
)
