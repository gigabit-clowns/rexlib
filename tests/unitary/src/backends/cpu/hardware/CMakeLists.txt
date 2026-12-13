# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_busy_flag.cpp
		test_chunk_range.cpp
		test_cpu_command_queue.cpp
		test_cpu_device.cpp
		test_cpu_device_backend.cpp
		test_cpu_device_session.cpp
		test_functor_program.cpp
		test_thread_pool.cpp
)
