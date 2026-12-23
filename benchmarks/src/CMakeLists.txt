# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-benchmarks
	PRIVATE
		main.cpp
)

add_subdirectory(backends)
add_subdirectory(em)
add_subdirectory(fixtures)
add_subdirectory(functional)
