# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		cuda_command_queue.cpp
		cuda_device.cpp
		cuda_device_backend.cpp
		device_guard.cpp
		device_memory_resource.cpp
		device_profile.cpp
		device_table.cpp
		error.cpp
		event.cpp
		event_recorder.cpp
		host_step.cpp
		launch_context.cpp
		pinned_memory_resource.cpp
		pooled_event_recorder.cpp
		stream_program.cpp
		stream_timeline.cpp
		stream_use_events.cpp
)
add_subdirectory(caching_allocator)
