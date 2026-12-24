# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_elementary_kernel_factory.cpp
		test_elementwise_program_builder.cpp
		test_functor_elementwise_kernel.cpp
		test_run_function_elementwise_kernel.cpp
)
