# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		resize_half_spectrum_2d_launch_table.cu
		resize_half_spectrum_2d_program.cpp
		translate_half_spectrum_2d_launch_table.cu
		translate_half_spectrum_2d_program.cpp
)
