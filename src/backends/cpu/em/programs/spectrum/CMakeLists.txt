# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-programs-obj
	PRIVATE
		half_spectrum_radial_average_2d_program.cpp
		half_spectrum_radial_average_3d_program.cpp
		half_spectrum_radial_correlation_2d_program.cpp
		half_spectrum_radial_correlation_3d_program.cpp
		half_spectrum_radial_count_2d_program.cpp
		half_spectrum_radial_count_3d_program.cpp
		half_spectrum_radial_cross_power_2d_program.cpp
		half_spectrum_radial_cross_power_3d_program.cpp
		half_spectrum_radial_power_2d_program.cpp
		half_spectrum_radial_power_3d_program.cpp
		radial_half_spectrum_2d_program.cpp
		radial_half_spectrum_3d_program.cpp
		resize_half_spectrum_2d_program.cpp
		resize_half_spectrum_3d_program.cpp
)

add_subdirectory(translate_half_spectrum_2d)
