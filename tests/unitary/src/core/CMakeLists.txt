# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_backend_priority.cpp
		test_builtin_plugin_registration.cpp
		test_builtin_plugin_registry.cpp
		test_find_most_suitable_backend.cpp
		test_library_version.cpp
		test_plugin_compatibility_check.cpp
		test_service_catalog.cpp
		test_span.cpp
		test_version.cpp
)

add_subdirectory(binary)
add_subdirectory(dispatch)
add_subdirectory(hardware)
add_subdirectory(layout)
add_subdirectory(memory)
add_subdirectory(meta)
add_subdirectory(ndarray)
add_subdirectory(numerical)
add_subdirectory(operation)
add_subdirectory(system)
