# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-em-obj
	PRIVATE
		correlate_ctf_slices_operation.cpp
		correlate_slices_operation.cpp
		correlate_weighted_slices_operation.cpp
		match_ctf_slices_likelihood_operation.cpp
		match_slices_likelihood_operation.cpp
		match_weighted_slices_likelihood_operation.cpp
)
