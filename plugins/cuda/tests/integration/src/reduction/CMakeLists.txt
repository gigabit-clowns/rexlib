# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-integration-tests
	PRIVATE
		check_reduction_agreement.cpp
		cumulative_sum_tolerance.cpp
		fold_error.cpp
		logsumexp_tolerance.cpp
		matrix_product_tolerance.cpp
		product_tolerance.cpp
		reduction_lines.cpp
		reduction_subject.cpp
		softmax_tolerance.cpp
		sum_tolerance.cpp
		test_cumulative_sum_tolerance.cpp
		test_logsumexp_tolerance.cpp
		test_matrix_product_tolerance.cpp
		test_product_tolerance.cpp
		test_reduction_lines.cpp
		test_softmax_tolerance.cpp
		test_sum_tolerance.cpp
		test_vecdot_tolerance.cpp
		vecdot_tolerance.cpp
)
