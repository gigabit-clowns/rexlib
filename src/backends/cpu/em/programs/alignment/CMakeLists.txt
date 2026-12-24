# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-programs-obj
	PRIVATE
		correlate_ctf_slices_program.cpp
		correlate_slices_program.cpp
		correlate_weighted_slices_program.cpp
		match_ctf_slices_likelihood_program.cpp
		match_slices_likelihood_program.cpp
		match_weighted_slices_likelihood_program.cpp
)
