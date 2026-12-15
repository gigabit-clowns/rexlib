# SPDX-License-Identifier: GPL-3.0-only
#
# A8 WP1: the insertion spike. A standalone project: it needs only the CUDA
# toolkit, CMake 3.24 and a C++17 host compiler, and reads the library's
# header-only portable point forms from this checkout. See README.md.

cmake_minimum_required(VERSION 3.24)

if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
	set(CMAKE_CUDA_ARCHITECTURES native)
endif()
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

project(a8_insertion_spike LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

add_executable(a8_spike
	src/main.cu
	src/inputs.cu
	src/reference.cu
	src/prepare.cu
	src/s0_floor.cu
	src/s1_scatter.cu
	src/s2_columns.cu
	src/s3_tiles.cu
)
target_include_directories(a8_spike PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
target_compile_options(a8_spike PRIVATE
	$<$<COMPILE_LANGUAGE:CUDA>:-lineinfo>
)
