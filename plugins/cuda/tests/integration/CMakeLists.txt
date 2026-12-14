# SPDX-License-Identifier: GPL-3.0-only

add_executable(rexlib-cuda-integration-tests)
add_subdirectory(src)
target_link_libraries(
	rexlib-cuda-integration-tests
	PRIVATE
		rexlib::rexlib
		Catch2::Catch2WithMain
		Boost::headers # Math constants
		# To check that what the plugin hands out really is what it says it is,
		# which only the driver can answer.
		CUDA::cudart
)
# The tests load the plugin from the directory they run in, and on Windows
# the plugin and the tests import rexlib, whose DLL is not on the loader's
# search path. So both sit next to the executable.
#
# The plugin's copy is a file of its own, made again whenever the plugin is
# linked again: a step after the tests are linked would leave a stale copy
# when only the plugin changed. A target's name cannot appear in the output
# of a command, so the directory is set here and the file's name is spelled
# out.
get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(integration_test_directory ${CMAKE_CURRENT_BINARY_DIR})
if(is_multi_config)
	string(APPEND integration_test_directory /$<CONFIG>)
endif()
set_target_properties(
	rexlib-cuda-integration-tests
	PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${integration_test_directory}
)
set(
	integration_test_plugin_name
	${CMAKE_SHARED_MODULE_PREFIX}rexlib-cuda${CMAKE_SHARED_MODULE_SUFFIX}
)
set(
	integration_test_plugin
	${integration_test_directory}/${integration_test_plugin_name}
)
add_custom_command(
	OUTPUT ${integration_test_plugin}
	COMMAND
		${CMAKE_COMMAND} -E copy
		$<TARGET_FILE:rexlib-cuda>
		${integration_test_plugin}
	DEPENDS rexlib-cuda
	VERBATIM
)
add_custom_target(
	rexlib-cuda-integration-test-plugin
	DEPENDS ${integration_test_plugin}
)
add_dependencies(
	rexlib-cuda-integration-tests
	rexlib-cuda-integration-test-plugin
)
if(WIN32)
	add_custom_command(
		TARGET rexlib-cuda-integration-tests
		POST_BUILD
		COMMAND
			${CMAKE_COMMAND} -E copy
			$<TARGET_FILE:rexlib::rexlib>
			$<TARGET_FILE_DIR:rexlib-cuda-integration-tests>
		VERBATIM
	)
endif()

rexlib_cuda_enable_warnings(rexlib-cuda-integration-tests)
rexlib_cuda_register_tests(rexlib-cuda-integration-tests integration)
