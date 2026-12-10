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
