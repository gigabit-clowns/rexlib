# SPDX-License-Identifier: GPL-3.0-only

# $<TARGET_OBJECTS:> carries only the objects, so what is built from them
# picks up their usage requirements here instead.
add_library(rexlib-cuda-deps INTERFACE)
target_link_libraries(
	rexlib-cuda-deps
	INTERFACE
		rexlib::rexlib
		CCCL::libcudacxx
		CCCL::CUB
		CUDA::cudart
		CUDA::cufft
		Boost::headers # Container, Intrusive and Unordered
		spdlog::spdlog
)

# The unitary tests reach the plugin's internals, which have no installed
# headers, so they include them from here.
target_include_directories(
	rexlib-cuda-deps
	INTERFACE
		${CMAKE_CURRENT_SOURCE_DIR}
)

# Without it windows.h defines min and max as macros.
if(MSVC)
	target_compile_definitions(
		rexlib-cuda-deps
		INTERFACE
			NOMINMAX
	)
endif()

# What the portable code of rexlib marks is compiled for the device in the
# CUDA sources, and stays host code everywhere else. std::array and the other
# constexpr functions of the standard library are called from device code,
# and a call to anything else that is not marked for the device is an error.
target_compile_definitions(
	rexlib-cuda-deps
	INTERFACE
		"$<$<COMPILE_LANGUAGE:CUDA>:REXLIB_PORTABLE_FUNCTION=__host__ __device__>"
		$<$<COMPILE_LANGUAGE:CUDA>:REXLIB_KERNEL_ENTRY=__global__>
)
target_compile_options(
	rexlib-cuda-deps
	INTERFACE
		$<$<COMPILE_LANGUAGE:CUDA>:--expt-relaxed-constexpr>
		"$<$<COMPILE_LANGUAGE:CUDA>:${REXLIB_CUDA_DEVICE_RULE_OPTIONS}>"
)

# Compile the sources once into an object library, so that both the plugin and
# the unitary test executable can consume them. A MODULE cannot be linked
# against, which is what the tests would otherwise need.
add_library(rexlib-cuda-objects OBJECT)
target_sources(
	rexlib-cuda-objects
	PRIVATE
		cuda_plugin.cpp
		plugin_hook.cpp
)
add_subdirectory(dispatch)
add_subdirectory(em)
add_subdirectory(hardware)
add_subdirectory(libraries)
add_subdirectory(loops)
add_subdirectory(programs)
add_subdirectory(skeletons)
if(REXLIB_CUDA_SPIKE)
	add_subdirectory(spike)
endif()

set_target_properties(
	rexlib-cuda-objects
	PROPERTIES
		POSITION_INDEPENDENT_CODE ON
		# Only what is marked for export is exported: the entry points of
		# REXLIB_DEFINE_PLUGIN.
		CXX_VISIBILITY_PRESET hidden
		CUDA_VISIBILITY_PRESET hidden
		VISIBILITY_INLINES_HIDDEN ON
)
# CMake gives nvcc no flag for VISIBILITY_INLINES_HIDDEN.
if(NOT MSVC)
	target_compile_options(
		rexlib-cuda-objects
		PRIVATE
			$<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=-fvisibility-inlines-hidden>
	)
endif()
# The version reaches only the file that reports it.
set_property(
	SOURCE cuda_plugin.cpp
	APPEND PROPERTY COMPILE_DEFINITIONS
		REXLIB_CUDA_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
		REXLIB_CUDA_VERSION_MINOR=${PROJECT_VERSION_MINOR}
		REXLIB_CUDA_VERSION_PATCH=${PROJECT_VERSION_PATCH}
)
target_link_libraries(
	rexlib-cuda-objects
	PRIVATE
		rexlib-cuda-deps
)
rexlib_cuda_enable_warnings(rexlib-cuda-objects)

# Create the plugin. It is only loaded at runtime by the core's plugin manager
# and exposes no headers, so it is a MODULE and its dependencies stay private.
add_library(rexlib-cuda MODULE $<TARGET_OBJECTS:rexlib-cuda-objects>)
target_link_libraries(
	rexlib-cuda
	PRIVATE
		rexlib-cuda-deps
)
# The static dependencies' symbols stay inside the module.
if(UNIX AND NOT APPLE)
	target_link_options(rexlib-cuda PRIVATE LINKER:--exclude-libs,ALL)
endif()

# No headers and no exported config: the plugin has no public interface.
# rexlib owns where a plugin goes and how it reaches the library, so the
# destination and the RPATH back to it come from its exported helper.
if(REXLIB_CUDA_INSTALL)
	rexlib_install_plugin(rexlib-cuda)
endif()
