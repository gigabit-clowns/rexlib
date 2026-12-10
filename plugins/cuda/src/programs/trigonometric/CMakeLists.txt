# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		atan2_launch_table.cu
		atan2_program.cpp
		cos_launch_table.cu
		cos_program.cpp
		cosh_launch_table.cu
		cosh_program.cpp
		degrees_launch_table.cu
		degrees_program.cpp
		radians_launch_table.cu
		radians_program.cpp
)
