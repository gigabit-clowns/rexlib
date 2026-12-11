# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-integration-tests
	PRIVATE
		test_arithmetic.cpp
		test_bitwise.cpp
		test_compare.cpp
		test_complex.cpp
		test_copy.cpp
		test_creation.cpp
		test_fill.cpp
		test_fixture.cpp
		test_floating_point.cpp
		test_load.cpp
		test_logical.cpp
		test_memory.cpp
		test_power.cpp
		test_queue.cpp
		test_random.cpp
		test_reduction.cpp
		test_rounding.cpp
		test_selection.cpp
		test_trigonometric.cpp
)
add_subdirectory(differential)
add_subdirectory(elementwise)
add_subdirectory(reduction)
