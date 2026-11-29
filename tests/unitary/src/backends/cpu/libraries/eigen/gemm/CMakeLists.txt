# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_dispatch_extent.cpp
		test_eigen_gemm.cpp
		test_eigen_gemm_product.cpp
		test_resolve_eigen_gemm.cpp
)
