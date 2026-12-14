# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		host_copy.cpp
		core_map_schedule.cpp
		core_walk.cpp
		device_core.cpp
		index_operands.cpp
		kernel_layout.cpp
		launch_geometry.cpp
)
