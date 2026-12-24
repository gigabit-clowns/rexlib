# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_half_spectrum_frequencies.cpp
		test_half_spectrum_radial_count_2d_functor.cpp
		test_half_spectrum_radial_count_3d_functor.cpp
		test_half_spectrum_resize.cpp
		test_half_spectrum_translation.cpp
		test_signed_frequency.cpp
)
