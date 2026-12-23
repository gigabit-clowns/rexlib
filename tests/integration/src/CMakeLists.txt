# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-integration-tests
	PRIVATE
		main.cpp
)

add_subdirectory(backends)
add_subdirectory(core)
add_subdirectory(functional)
