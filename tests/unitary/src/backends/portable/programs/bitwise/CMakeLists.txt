# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_bitwise_and_functor.cpp
		test_bitwise_not_functor.cpp
		test_bitwise_or_functor.cpp
		test_bitwise_xor_functor.cpp
		test_left_shift_functor.cpp
		test_right_shift_functor.cpp
)
