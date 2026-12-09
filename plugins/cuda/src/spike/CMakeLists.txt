# SPDX-License-Identifier: GPL-3.0-only

# A0 spike. The first device translation units of the plugin.
target_sources(
	rexlib-cuda-objects
	PRIVATE
		add_launch_table.cu
		floor_divide_launch_table.cu
		launch_table.cpp
		planted.cu
)

# How the build supplies the expansion of the portable macros to device
# translation units: E1's three ways.
set(
	REXLIB_CUDA_SPIKE_MACROS "definition" CACHE STRING
	"definition, include or configuration"
)
set(cuda_only "$<COMPILE_LANGUAGE:CUDA>")
set(configuration ${CMAKE_CURRENT_SOURCE_DIR}/cuda/portable_configuration.hpp)
set(header_name <spike/cuda/portable_configuration.hpp$<ANGLE-R>)
if(REXLIB_CUDA_SPIKE_MACROS STREQUAL "definition")
	target_compile_definitions(
		rexlib-cuda-objects
		PRIVATE
			"$<${cuda_only}:REXLIB_PORTABLE_FUNCTION=__host__ __device__>"
			$<${cuda_only}:REXLIB_KERNEL_ENTRY=__global__>
	)
elseif(REXLIB_CUDA_SPIKE_MACROS STREQUAL "include")
	target_compile_options(
		rexlib-cuda-objects
		PRIVATE
			"$<${cuda_only}:SHELL:-include ${configuration}>"
	)
else()
	target_compile_definitions(
		rexlib-cuda-objects
		PRIVATE
			"$<${cuda_only}:REXLIB_PORTABLE_CONFIGURATION=${header_name}>"
	)
endif()
