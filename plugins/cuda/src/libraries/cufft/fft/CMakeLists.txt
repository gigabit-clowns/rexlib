# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		cufft_error.cpp
		cufft_fft.cpp
		cufft_plan.cpp
		cufft_plan_key.cpp
)
