# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_abs2_functor.cpp
		test_cbrt_functor.cpp
		test_exp_functor.cpp
		test_exp2_functor.cpp
		test_expm1_functor.cpp
		test_log_functor.cpp
		test_log10_functor.cpp
		test_log1p_functor.cpp
		test_log2_functor.cpp
		test_power_functor.cpp
		test_reciprocal_functor.cpp
		test_softmax_map_functor.cpp
		test_softmax_statistics_reducer.cpp
		test_sqrt_functor.cpp
		test_square_functor.cpp
)
