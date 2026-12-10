# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		bitwise_and_launch_table.cu
		bitwise_and_program.cpp
		bitwise_not_launch_table.cu
		bitwise_not_program.cpp
		bitwise_or_launch_table.cu
		bitwise_or_program.cpp
		bitwise_xor_launch_table.cu
		bitwise_xor_program.cpp
		left_shift_launch_table.cu
		left_shift_program.cpp
		right_shift_launch_table.cu
		right_shift_program.cpp
)
