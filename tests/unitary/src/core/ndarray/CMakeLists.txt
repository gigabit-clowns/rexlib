# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_access_hazard_tracker.cpp
		test_array.cpp
		test_array_descriptor.cpp
		test_array_implementation.cpp
		test_array_ref.cpp
		test_array_wait.cpp
		test_const_array.cpp
		test_const_array_ref.cpp
		test_content_stamp_source.cpp
		test_host_access.cpp
)
