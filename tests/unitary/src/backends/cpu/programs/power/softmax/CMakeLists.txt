# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_softmax_map_kernel.cpp
		test_softmax_reduction_kernel.cpp
		test_softmax_statistics.cpp
)
