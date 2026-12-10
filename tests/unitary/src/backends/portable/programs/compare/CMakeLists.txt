# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_equal_functor.cpp
		test_greater_functor.cpp
		test_greater_equal_functor.cpp
		test_less_functor.cpp
		test_less_equal_functor.cpp
		test_not_equal_functor.cpp
)
