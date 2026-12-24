# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_correlate_ctf_slices_operation.cpp
		test_correlate_slices_operation.cpp
		test_correlate_weighted_slices_operation.cpp
		test_match_ctf_slices_likelihood_operation.cpp
		test_match_slices_likelihood_operation.cpp
		test_match_weighted_slices_likelihood_operation.cpp
)
