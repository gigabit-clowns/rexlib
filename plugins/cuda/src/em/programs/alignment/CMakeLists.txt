# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		correlate_ctf_slices_program.cpp
		ctf_transfer_rows_launch_table.cu
		match_ctf_slices_likelihood_program.cpp
)
