# SPDX-License-Identifier: GPL-3.0-only

# The targets of an installed Catch2 are visible only below the directory that
# finds it, so those tests/ found are not visible here.
if(NOT TARGET Catch2::Catch2WithMain)
	find_package(Catch2 3.0.1 REQUIRED CONFIG)
endif()

# Not registered with CTest: a benchmark wants the machine to itself and is
# run by hand.
#
# The benchmarks of the public API use the shared library alone, as a user
# does. A plugin they load is linked to that same library, so both see one
# copy of its state. The device is opened with the fixtures of the
# conformance suite.
add_executable(rexlib-benchmarks)
# The benchmarks of the CPU backend's internals reach symbols the shared
# library hides, so they embed the component objects, as the unitary suite
# does.
add_executable(rexlib-cpu-benchmarks)
add_subdirectory(src)

target_link_libraries(
	rexlib-benchmarks
	PRIVATE
		rexlib-conformance-fixtures
)

target_compile_definitions(
	rexlib-cpu-benchmarks
	PRIVATE
		REXLIB_NO_EXPORTS
)
target_include_directories(
	rexlib-cpu-benchmarks
	PRIVATE
		${PROJECT_SOURCE_DIR}/src
		${PROJECT_SOURCE_DIR}/tests/unitary/src
)
target_link_libraries(
	rexlib-cpu-benchmarks
	PRIVATE
		rexlib-core-obj
		rexlib-ops-obj
		rexlib-functional-obj
		rexlib-cpu-obj
		rexlib-cpu-programs-obj
		rexlib-em-obj
		rexlib
		Catch2::Catch2WithMain
)

rexlib_enable_warnings(rexlib-benchmarks)
rexlib_enable_warnings(rexlib-cpu-benchmarks)
