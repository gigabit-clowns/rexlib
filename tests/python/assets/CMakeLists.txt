# SPDX-License-Identifier: GPL-3.0-only

add_subdirectory(dummy_plugin1)
add_subdirectory(dummy_plugin2)

# Shared with the tests of the library.
add_subdirectory(
	${CMAKE_CURRENT_SOURCE_DIR}/../../assets/deferred_plugin
	${CMAKE_CURRENT_BINARY_DIR}/deferred_plugin
)
