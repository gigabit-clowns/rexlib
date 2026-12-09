# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-integration-tests
	PRIVATE
		test_cpu_plugin.cpp
)

add_subdirectory(functional)
