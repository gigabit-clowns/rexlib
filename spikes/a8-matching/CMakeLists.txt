# SPDX-License-Identifier: GPL-3.0-only
#
# A8 WP4: the matching spike. A standalone project: it needs only the CUDA
# toolkit, CMake 3.24 and a C++17 host compiler, and reads the library's
# header-only portable point forms from this checkout. See README.md.

cmake_minimum_required(VERSION 3.24)

if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
	set(CMAKE_CUDA_ARCHITECTURES native)
endif()
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

project(a8_matching_spike LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

add_executable(a8_match
	src/main.cu
	src/inputs.cu
	src/reference.cu
	src/extract.cu
	src/image_side.cu
	src/power.cu
	src/m1_fused.cu
	src/m2_product.cu
	src/k_correlate.cu
)
target_include_directories(a8_match PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
target_compile_options(a8_match PRIVATE
	$<$<COMPILE_LANGUAGE:CUDA>:-lineinfo>
	$<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=-ffp-contract=off>
)

# The tensor-core units are inline PTX: each is built only where the
# toolkit assembles its instruction for the architecture.
try_compile(SPIKE_HAS_TF32_MMA
	${CMAKE_CURRENT_BINARY_DIR}/probe_tf32
	${CMAKE_CURRENT_SOURCE_DIR}/cmake/probe_tf32.cu
	CUDA_STANDARD 17
)
try_compile(SPIKE_HAS_F64_MMA
	${CMAKE_CURRENT_BINARY_DIR}/probe_f64
	${CMAKE_CURRENT_SOURCE_DIR}/cmake/probe_f64.cu
	CUDA_STANDARD 17
)
message(STATUS "TF32 MMA unit: ${SPIKE_HAS_TF32_MMA}")
message(STATUS "FP64 MMA unit: ${SPIKE_HAS_F64_MMA}")
if(SPIKE_HAS_TF32_MMA)
	target_sources(a8_match PRIVATE src/m3_tensor.cu)
	target_compile_definitions(a8_match PRIVATE SPIKE_HAS_TF32_MMA)
endif()
if(SPIKE_HAS_F64_MMA)
	target_sources(a8_match PRIVATE src/m3_double.cu)
	target_compile_definitions(a8_match PRIVATE SPIKE_HAS_F64_MMA)
endif()

# The speed mark, where the toolkit ships cuBLAS.
find_package(CUDAToolkit)
if(TARGET CUDA::cublas)
	target_link_libraries(a8_match PRIVATE CUDA::cublas)
	target_compile_definitions(a8_match PRIVATE SPIKE_HAS_CUBLAS)
	message(STATUS "cuBLAS mark: TRUE")
else()
	message(STATUS "cuBLAS mark: FALSE")
endif()
