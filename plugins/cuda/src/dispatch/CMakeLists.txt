# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		cuda_program_builder.cpp
		cuda_program_builder_registry.cpp
		device_table_values_key.cpp
		memory_reach.cpp
)
