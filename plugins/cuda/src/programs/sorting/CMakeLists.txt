# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		top_k_launch_table.cu
		top_k_program.cpp
)
