# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_default_kernel_factory.cpp
)

add_subdirectory(batch_reduce_map)
add_subdirectory(batched_core)
add_subdirectory(elementwise)
add_subdirectory(fourier)
add_subdirectory(reduction)
add_subdirectory(roll)
