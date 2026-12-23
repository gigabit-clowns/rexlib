# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-integration-tests
	PRIVATE
		test_plugin_manager.cpp
)

add_subdirectory(dispatch)
add_subdirectory(ndarray)
