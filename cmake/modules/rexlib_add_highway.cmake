# SPDX-License-Identifier: GPL-3.0-only

include(rexlib_add_dependency)

# Builds the Highway in SOURCE_DIR with the project, static, as hwy::hwy, the
# name its installed package gives it.
#
#   rexlib_add_highway(SOURCE_DIR <dir>)
#
# Highway's own CMakeLists always adds a library and a program of its tests,
# whose sources the source distribution leaves out. Its sources are left
# unbuilt and the target is defined here, from the two files that choose the
# target of a dynamic dispatch. hwy/contrib is headers.
function(rexlib_add_highway)
	cmake_parse_arguments(PARSE_ARGV 0 arg "" "SOURCE_DIR" "")

	rexlib_add_dependency(
		highway
		SOURCE_DIR "${arg_SOURCE_DIR}"
		CHECK hwy/highway.h
		SOURCE_SUBDIR do-not-build
	)

	add_library(
		hwy
		STATIC
			"${highway_SOURCE_DIR}/hwy/abort.cc"
			"${highway_SOURCE_DIR}/hwy/targets.cc"
	)
	add_library(hwy::hwy ALIAS hwy)
	set_target_properties(
		hwy
		PROPERTIES
			POSITION_INDEPENDENT_CODE ON
			CXX_VISIBILITY_PRESET hidden
			VISIBILITY_INLINES_HIDDEN ON
	)
	target_compile_definitions(
		hwy
		PUBLIC
			HWY_STATIC_DEFINE
	)
	target_compile_features(
		hwy
		PRIVATE
			cxx_std_17
	)
	target_include_directories(
		hwy
		SYSTEM PUBLIC
			"${highway_SOURCE_DIR}"
	)
endfunction()
