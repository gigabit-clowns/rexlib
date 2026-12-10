# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-integration-tests
	PRIVATE
		test_arithmetic.cpp
		test_bitwise.cpp
		test_compare.cpp
		test_copy.cpp
		test_fill.cpp
		test_fixture.cpp
		test_load.cpp
		test_logical.cpp
		test_memory.cpp
		test_queue.cpp
)
add_subdirectory(differential)
add_subdirectory(elementwise)
