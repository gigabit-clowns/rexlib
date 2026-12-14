# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		cross_launch_table.cu
		cross_program.cpp
		matmul_launch_table.cu
		matmul_program.cpp
		matvec_launch_table.cu
		matvec_program.cpp
		vecdot_launch_table.cu
		vecdot_program.cpp
		vecmat_launch_table.cu
		vecmat_program.cpp
)
