# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_arithmetic.cpp
		test_array_axes.cpp
		test_bitwise.cpp
		test_cast.cpp
		test_compare.cpp
		test_complex.cpp
		test_creation.cpp
		test_floating_point.cpp
		test_fourier.cpp
		test_indexing.cpp
		test_linalg.cpp
		test_logical.cpp
		test_power.cpp
		test_random.cpp
		test_reshaping.cpp
		test_reduction.cpp
		test_rounding.cpp
		test_selection.cpp
		test_sorting.cpp
		test_transfer.cpp
		test_trigonometric.cpp
		test_view.cpp
)
