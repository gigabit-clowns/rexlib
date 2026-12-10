# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_is_finite_functor.cpp
		test_is_inf_functor.cpp
		test_is_nan_functor.cpp
		test_logical_and_functor.cpp
		test_logical_not_functor.cpp
		test_logical_or_functor.cpp
		test_logical_xor_functor.cpp
)
