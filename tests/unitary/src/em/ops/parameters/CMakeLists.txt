# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_check_pixel_size.cpp
		test_ctf_optics.cpp
		test_gridding_profile.cpp
		test_gridding_window.cpp
		test_weight_precision.cpp
)
