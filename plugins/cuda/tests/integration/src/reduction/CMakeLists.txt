# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-integration-tests
	PRIVATE
		check_reduction_agreement.cpp
		reduction_lines.cpp
		reduction_subject.cpp
		sum_tolerance.cpp
		test_reduction_lines.cpp
		test_sum_tolerance.cpp
)
