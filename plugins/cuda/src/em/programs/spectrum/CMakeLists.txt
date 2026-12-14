# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		radial_half_spectrum_2d_launch_table.cu
		radial_half_spectrum_2d_program.cpp
		radial_half_spectrum_3d_launch_table.cu
		radial_half_spectrum_3d_program.cpp
		resize_half_spectrum_2d_launch_table.cu
		resize_half_spectrum_2d_program.cpp
		translate_half_spectrum_2d_launch_table.cu
		translate_half_spectrum_2d_program.cpp
)
