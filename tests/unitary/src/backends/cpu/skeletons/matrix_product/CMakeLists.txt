# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_matrix_matrix_product.cpp
		test_matrix_product_kernel.cpp
		test_matrix_vector_product.cpp
		test_vector_matrix_product.cpp
)
