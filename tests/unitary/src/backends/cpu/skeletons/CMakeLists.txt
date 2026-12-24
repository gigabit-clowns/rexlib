# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_default_kernel_factory.cpp
)

add_subdirectory(batched_core)
add_subdirectory(elementwise)
add_subdirectory(fourier)
add_subdirectory(lookup)
add_subdirectory(matrix_product)
add_subdirectory(reduce_map)
add_subdirectory(reduction)
add_subdirectory(roll)
add_subdirectory(scan)
add_subdirectory(scatter)
add_subdirectory(sort)
add_subdirectory(top_selection)
