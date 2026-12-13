# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		test_fourier_plan.cpp
		test_fourier_program_builder.cpp
		test_fourier_transform_geometry.cpp
)
