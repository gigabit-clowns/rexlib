# SPDX-License-Identifier: GPL-3.0-only

include(FetchContent)

# Adds the dependency NAME to the project from its sources in SOURCE_DIR.
#
#   rexlib_cuda_add_dependency(
#   	<name> SOURCE_DIR <dir> CHECK <file> [SOURCE_SUBDIR <subdir>]
#   )
#
# CHECK is one of the dependency's own files, relative to SOURCE_DIR. When it
# is missing, as when the git submodules were not checked out, the configure
# stops with the command to run, unless FETCHCONTENT_SOURCE_DIR_<NAME> points
# at other sources. A SOURCE_SUBDIR that holds no CMakeLists.txt leaves the
# sources unbuilt.
#
# <name>_SOURCE_DIR and <name>_BINARY_DIR, with <name> in lower case, are set
# for the caller, as FetchContent sets them, and so is what the dependency
# adds to CMAKE_MODULE_PATH for its parent.
function(rexlib_cuda_add_dependency name)
	cmake_parse_arguments(
		PARSE_ARGV 1 arg
		""
		"SOURCE_DIR;CHECK;SOURCE_SUBDIR"
		""
	)

	string(TOUPPER ${name} upper)
	string(TOLOWER ${name} lower)

	if(
		NOT FETCHCONTENT_SOURCE_DIR_${upper}
		AND NOT EXISTS "${arg_SOURCE_DIR}/${arg_CHECK}"
	)
		message(
			FATAL_ERROR
			"The sources of ${name} are missing from ${arg_SOURCE_DIR}. "
			"Check out the git submodules: "
			"git submodule update --init --depth 1"
		)
	endif()

	set(options)
	if(arg_SOURCE_SUBDIR)
		list(APPEND options SOURCE_SUBDIR ${arg_SOURCE_SUBDIR})
	endif()

	FetchContent_Declare(${name} SOURCE_DIR "${arg_SOURCE_DIR}" ${options})
	FetchContent_MakeAvailable(${name})

	set(${lower}_SOURCE_DIR "${${lower}_SOURCE_DIR}" PARENT_SCOPE)
	set(${lower}_BINARY_DIR "${${lower}_BINARY_DIR}" PARENT_SCOPE)
	set(CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH}" PARENT_SCOPE)
endfunction()
