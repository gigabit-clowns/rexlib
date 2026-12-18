# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-integration-tests
	PRIVATE
		ctf_tolerance.cpp
		slice_extraction_tolerance.cpp
		slice_insertion_tolerance.cpp
		slice_matching_tolerance.cpp
		spectrum_tolerance.cpp
		test_alignment.cpp
		test_ctf_tolerance.cpp
		test_insertion.cpp
		test_optics.cpp
		test_projection.cpp
		test_reconstruction.cpp
		test_slice_extraction_tolerance.cpp
		test_slice_insertion_tolerance.cpp
		test_slice_matching_tolerance.cpp
		test_spectrum.cpp
		test_spectrum_tolerance.cpp
)
