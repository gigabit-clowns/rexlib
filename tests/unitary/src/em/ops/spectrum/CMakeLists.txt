# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_half_spectrum_radial_average_2d_operation.cpp
		test_half_spectrum_radial_average_3d_operation.cpp
		test_half_spectrum_radial_count_2d_operation.cpp
		test_half_spectrum_radial_count_3d_operation.cpp
		test_half_spectrum_radial_power_2d_operation.cpp
		test_half_spectrum_radial_power_3d_operation.cpp
		test_radial_half_spectrum_2d_operation.cpp
		test_radial_half_spectrum_3d_operation.cpp
		test_resize_half_spectrum_2d_operation.cpp
		test_resize_half_spectrum_3d_operation.cpp
		test_translate_half_spectrum_2d_operation.cpp
)
