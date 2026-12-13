# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		test_cufft_error.cpp
		test_cufft_fft.cpp
		test_cufft_plan.cpp
		test_cufft_plan_key.cpp
)
