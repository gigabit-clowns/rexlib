# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_scatter_kernel.cpp
		test_scatter_loop_functor.cpp
		test_scatter_program_builder.cpp
)
