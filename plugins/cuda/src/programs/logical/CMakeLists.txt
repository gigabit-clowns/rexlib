# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		is_finite_launch_table.cu
		is_finite_program.cpp
		is_inf_launch_table.cu
		is_inf_program.cpp
		is_nan_launch_table.cu
		is_nan_program.cpp
		logical_and_launch_table.cu
		logical_and_program.cpp
		logical_not_launch_table.cu
		logical_not_program.cpp
		logical_or_launch_table.cu
		logical_or_program.cpp
		logical_xor_launch_table.cu
		logical_xor_program.cpp
)
