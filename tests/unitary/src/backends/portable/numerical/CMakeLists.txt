# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_arithmetic.cpp
		test_boolean_cast.cpp
		test_floor_division.cpp
		test_floor_square_root.cpp
		test_integer_power.cpp
		test_is_complex_value.cpp
		test_ordering.cpp
		test_rounded_square_root.cpp
		test_rounding.cpp
		test_sign.cpp
		test_truncated_division.cpp
)
