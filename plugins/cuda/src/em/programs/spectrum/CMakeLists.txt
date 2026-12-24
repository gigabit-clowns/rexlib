# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		half_spectrum_radial_average_2d_launch_table.cu
		half_spectrum_radial_average_2d_program.cpp
		half_spectrum_radial_average_3d_launch_table.cu
		half_spectrum_radial_average_3d_program.cpp
		half_spectrum_radial_count_2d_launch_table.cu
		half_spectrum_radial_count_2d_program.cpp
		half_spectrum_radial_count_3d_launch_table.cu
		half_spectrum_radial_count_3d_program.cpp
		half_spectrum_radial_power_2d_launch_table.cu
		half_spectrum_radial_power_2d_program.cpp
		half_spectrum_radial_power_3d_launch_table.cu
		half_spectrum_radial_power_3d_program.cpp
		radial_half_spectrum_2d_launch_table.cu
		radial_half_spectrum_2d_program.cpp
		radial_half_spectrum_3d_launch_table.cu
		radial_half_spectrum_3d_program.cpp
		resize_half_spectrum_2d_launch_table.cu
		resize_half_spectrum_2d_program.cpp
		resize_half_spectrum_3d_launch_table.cu
		resize_half_spectrum_3d_program.cpp
		translate_half_spectrum_2d_launch_table.cu
		translate_half_spectrum_2d_program.cpp
)
