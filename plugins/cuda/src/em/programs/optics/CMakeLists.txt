# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		ctf_1d_launch_table.cu
		ctf_1d_program.cpp
		ctf_2d_launch_table.cu
		ctf_2d_program.cpp
)
