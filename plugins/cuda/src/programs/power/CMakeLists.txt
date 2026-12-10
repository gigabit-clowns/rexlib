# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		cbrt_launch_table.cu
		cbrt_program.cpp
		exp_launch_table.cu
		exp_program.cpp
		exp2_launch_table.cu
		exp2_program.cpp
		expm1_launch_table.cu
		expm1_program.cpp
		log_launch_table.cu
		log_program.cpp
		log10_launch_table.cu
		log10_program.cpp
		log1p_launch_table.cu
		log1p_program.cpp
		log2_launch_table.cu
		log2_program.cpp
		reciprocal_launch_table.cu
		reciprocal_program.cpp
		sqrt_launch_table.cu
		sqrt_program.cpp
		square_launch_table.cu
		square_program.cpp
)
