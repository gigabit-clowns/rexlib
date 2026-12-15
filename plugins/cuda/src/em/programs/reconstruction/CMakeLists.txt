# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		correct_gridding_3d_launch_table.cu
		correct_gridding_3d_program.cpp
		gridding_correction_factors_key.cpp
)
