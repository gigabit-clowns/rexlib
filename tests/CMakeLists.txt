# SPDX-License-Identifier: GPL-3.0-only

# Declared here rather than beside the other toggles, because these two
# dependencies exist only while the tests are built.
cmake_dependent_option(
	REXLIB_USE_SYSTEM_CATCH2
	"Find an installed Catch2 rather than building it"
	OFF
	"NOT REXLIB_USE_SYSTEM_DEPENDENCIES"
	ON
)
cmake_dependent_option(
	REXLIB_USE_SYSTEM_TROMPELOEIL
	"Find an installed trompeloeil rather than building it"
	OFF
	"NOT REXLIB_USE_SYSTEM_DEPENDENCIES"
	ON
)

if(REXLIB_USE_SYSTEM_CATCH2)
	find_package(Catch2 3.0.1 REQUIRED CONFIG)
else()
	include(rexlib_add_catch2)
	rexlib_add_catch2(SOURCE_DIR ${PROJECT_SOURCE_DIR}/third_party/catch2)
endif()

if(REXLIB_USE_SYSTEM_TROMPELOEIL)
	find_package(trompeloeil 42 REQUIRED CONFIG)
else()
	include(rexlib_add_trompeloeil)
	rexlib_add_trompeloeil(
		SOURCE_DIR ${PROJECT_SOURCE_DIR}/third_party/trompeloeil
	)
endif()

include(Catch)

# Registers the cases of a test executable with CTest, either one by one or
# as a single test that runs them all. The single test is what a run under a
# slow tool wants, since it starts the executable once. The label goes on
# either registration, so that ctest -L selects a suite whichever way its
# cases were registered.
#
# Catch2 lists the cases through CMake's JSON support, which CMake 3.18 does
# not have, so there the single test is the only choice.
#
# An argument after the label is passed to every run of the executable, but
# not to the run that lists its cases. Catch2 passes all of them to a case as
# a single argument, so there is at most one, in the form --option=value.
function(rexlib_register_tests TARGET LABEL)
	if(REXLIB_REGISTER_TESTS_PER_BINARY OR CMAKE_VERSION VERSION_LESS 3.19)
		add_test(NAME ${TARGET} COMMAND ${TARGET} ${ARGN})
		set_tests_properties(
			${TARGET}
			PROPERTIES
				TIMEOUT 3600
				LABELS ${LABEL}
		)
	else()
		catch_discover_tests(
			${TARGET}
			EXTRA_ARGS ${ARGN}
			PROPERTIES LABELS ${LABEL}
		)
	endif()
endfunction()

add_subdirectory(assets)
add_subdirectory(unitary)
add_subdirectory(integration)
add_subdirectory(conformance)

if(REXLIB_INSTALL)
	add_subdirectory(install)
endif()
