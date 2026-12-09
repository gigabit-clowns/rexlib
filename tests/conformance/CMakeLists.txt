# SPDX-License-Identifier: GPL-3.0-only

add_executable(rexlib-conformance-tests)
add_subdirectory(src)
target_link_libraries(
	rexlib-conformance-tests
	PRIVATE
		rexlib
		Catch2::Catch2
)

rexlib_enable_warnings(rexlib-conformance-tests)

# In the tree the suite runs on the CPU, the default device, where an
# unsupported operation fails its case.
rexlib_register_tests(
	rexlib-conformance-tests
	conformance
	--unsupported=fail
)
