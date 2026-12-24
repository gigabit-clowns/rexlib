# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_background_moments_kernel.cpp
		test_centred_ball.cpp
		test_standard_normal_run.cpp
		test_standardization_map_kernel.cpp
		test_standardize_background_kernel.cpp
)
