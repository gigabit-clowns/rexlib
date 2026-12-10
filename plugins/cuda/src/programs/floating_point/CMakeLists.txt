# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		copysign_launch_table.cu
		copysign_program.cpp
		sign_bit_launch_table.cu
		sign_bit_program.cpp
)
