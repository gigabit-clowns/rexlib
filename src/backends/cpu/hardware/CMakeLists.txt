# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-obj
	PRIVATE
		busy_flag.cpp
		chunk_range.cpp
		cpu_command_queue.cpp
		cpu_device.cpp
		cpu_device_backend.cpp
		cpu_device_properties.cpp
		cpu_device_session.cpp
		thread_pool.cpp
)
