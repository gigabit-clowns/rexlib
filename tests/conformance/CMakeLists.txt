# SPDX-License-Identifier: GPL-3.0-only

# The fixtures are a library of their own, since the integration suite's CPU
# cases are built on them too. Their headers are found from the source tree.
add_library(rexlib-conformance-fixtures STATIC)
add_executable(rexlib-conformance-tests)
add_subdirectory(src)
target_include_directories(
	rexlib-conformance-fixtures
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(
	rexlib-conformance-fixtures
	PUBLIC
		rexlib
		Catch2::Catch2
)
target_link_libraries(
	rexlib-conformance-tests
	PRIVATE
		rexlib-conformance-fixtures
)

rexlib_enable_warnings(rexlib-conformance-fixtures)
rexlib_enable_warnings(rexlib-conformance-tests)

# In the tree the suite runs on the CPU, the default device, where an
# unsupported operation fails its case.
rexlib_register_tests(
	rexlib-conformance-tests
	conformance
	--unsupported=fail
)

# And on a device that runs a command when it is first waited for, with the
# CPU's programs, where an operation that does not wait for its operands
# computes from what they held before.
add_dependencies(rexlib-conformance-tests rexlib-test-assets)
add_test(
	NAME rexlib-conformance-deferred
	COMMAND
		rexlib-conformance-tests
		--device deferred
		--unsupported fail
)
set_tests_properties(
	rexlib-conformance-deferred
	PROPERTIES
		ENVIRONMENT "REXLIB_PLUGINS_PATH=${REXLIB_DEFERRED_PLUGIN_DIRECTORY}"
		LABELS conformance
		TIMEOUT 3600
)

# A memory checker sees the same programs in the run on the CPU.
set_property(
	GLOBAL APPEND PROPERTY REXLIB_MEMCHECK_IGNORE
	rexlib-conformance-deferred
)

if(NOT REXLIB_INSTALL)
	return()
endif()

# Installed for a plugin to run on its own device, only when asked for by its
# component, so that an install of the library does not carry a test program.
# The package gives it as rexlib::conformance-tests under the component
# "conformance".
set_target_properties(
	rexlib-conformance-tests
	PROPERTIES
		EXPORT_NAME conformance-tests
)

# The library is found from the installed program as from the build tree's.
file(
	RELATIVE_PATH REXLIB_CONFORMANCE_LIBRARY_PATH
	${CMAKE_INSTALL_FULL_BINDIR}
	${CMAKE_INSTALL_FULL_LIBDIR}
)
if(APPLE)
	set_property(
		TARGET rexlib-conformance-tests
		APPEND PROPERTY INSTALL_RPATH
			"@loader_path/${REXLIB_CONFORMANCE_LIBRARY_PATH}"
	)
elseif(UNIX)
	set_property(
		TARGET rexlib-conformance-tests
		APPEND PROPERTY INSTALL_RPATH
			"$ORIGIN/${REXLIB_CONFORMANCE_LIBRARY_PATH}"
	)
endif()

install(
	TARGETS rexlib-conformance-tests
	EXPORT rexlib-conformance-targets
	RUNTIME
		DESTINATION ${CMAKE_INSTALL_BINDIR}
		COMPONENT rexlib_conformance
	EXCLUDE_FROM_ALL
)
install(
	EXPORT rexlib-conformance-targets
	FILE rexlib-conformance-targets.cmake
	NAMESPACE rexlib::
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/rexlib
	COMPONENT rexlib_conformance
	EXCLUDE_FROM_ALL
)
