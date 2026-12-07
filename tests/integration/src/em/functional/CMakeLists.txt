# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-integration-tests
	PRIVATE
		test_cpu_alignment.cpp
		test_cpu_optics.cpp
		test_cpu_preprocessing.cpp
		test_cpu_projection.cpp
		test_cpu_reconstruction.cpp
		test_cpu_spectrum.cpp
)
