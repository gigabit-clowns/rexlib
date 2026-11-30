# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_inner_loop_stride_dispatch.cpp
		test_operand_pointers.cpp
		test_strided_pointer_iterator.cpp
)
