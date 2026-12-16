# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		correct_gridding_3d_launch_table.cu
		correct_gridding_3d_program.cpp
		gridding_correction_factors_key.cpp
		insert_ctf_slices_launch_table.cu
		insert_ctf_slices_program.cpp
		insert_slices_launch_table.cu
		insert_slices_program.cpp
		insert_weighted_slices_launch_table.cu
		insert_weighted_slices_program.cpp
)
