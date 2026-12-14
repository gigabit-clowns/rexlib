# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		test_core_map_schedule.cpp
		test_core_walk.cpp
		test_device_core.cpp
		test_fast_divisor.cpp
		test_host_copy.cpp
		test_index_operands.cpp
		test_kernel_layout.cpp
		test_launch_geometry.cpp
)
