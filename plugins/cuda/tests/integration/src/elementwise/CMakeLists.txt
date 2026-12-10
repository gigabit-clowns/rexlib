# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-integration-tests
	PRIVATE
		check_elementwise_agreement.cpp
		elementwise_subject.cpp
		precision_tolerances.cpp
		test_elementwise_subject.cpp
		test_precision_tolerances.cpp
)
