# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		test_gridding_correction_factors_key.cpp
		test_insert_slices_launchers.cpp
		test_reconstruction_launch_tables.cpp
)
