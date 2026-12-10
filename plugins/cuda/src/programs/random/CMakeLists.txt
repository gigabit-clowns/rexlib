# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		fold_in_key_launch_table.cu
		fold_in_key_program.cpp
		split_key_launch_table.cu
		split_key_program.cpp
)
