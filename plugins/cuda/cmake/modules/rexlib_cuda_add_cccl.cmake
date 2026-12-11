# SPDX-License-Identifier: GPL-3.0-only

include(rexlib_cuda_add_dependency)

# Makes the libcu++ and the CUB of the CCCL in SOURCE_DIR available as
# CCCL::libcudacxx and CCCL::CUB, as its installed package does.
#
#   rexlib_cuda_add_cccl(SOURCE_DIR <dir>)
#
# Only headers are wanted, so CCCL's sources are left unbuilt and the targets
# are defined here. Their directories are ordinary ones rather than system
# ones, as in CCCL's package: nvcc searches the toolkit's own headers before
# every system directory, and the toolkit's CCCL would be the one included.
# CUB includes headers of Thrust, so its target holds Thrust's directory as
# well, as CCCL's package links CUB to a Thrust of headers alone.
function(rexlib_cuda_add_cccl)
	cmake_parse_arguments(PARSE_ARGV 0 arg "" "SOURCE_DIR" "")

	rexlib_cuda_add_dependency(
		cccl
		SOURCE_DIR "${arg_SOURCE_DIR}"
		CHECK libcudacxx/include/cuda/std/complex
		SOURCE_SUBDIR do-not-build
	)

	add_library(rexlib-cuda-libcudacxx INTERFACE)
	add_library(CCCL::libcudacxx ALIAS rexlib-cuda-libcudacxx)
	target_include_directories(
		rexlib-cuda-libcudacxx
		INTERFACE
			"${cccl_SOURCE_DIR}/libcudacxx/include"
	)

	add_library(rexlib-cuda-cub INTERFACE)
	add_library(CCCL::CUB ALIAS rexlib-cuda-cub)
	target_include_directories(
		rexlib-cuda-cub
		INTERFACE
			"${cccl_SOURCE_DIR}/cub"
			"${cccl_SOURCE_DIR}/thrust"
	)
	target_link_libraries(rexlib-cuda-cub INTERFACE CCCL::libcudacxx)
endfunction()
