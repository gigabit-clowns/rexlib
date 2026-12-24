# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		test_cuda_program_builder.cpp
		test_device_table_values_key.cpp
		test_find_device_table.cpp
		test_memory_reach.cpp
		test_pivot_type_index.cpp
)
