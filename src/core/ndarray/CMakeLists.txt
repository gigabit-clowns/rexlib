# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-core-obj
	PRIVATE
		access_hazard_tracker.cpp
		array.cpp
		array_descriptor.cpp
		array_ref.cpp
		array_wait.cpp
		const_array.cpp
		const_array_ref.cpp
		content_stamp_source.cpp
		host_access.cpp
)
