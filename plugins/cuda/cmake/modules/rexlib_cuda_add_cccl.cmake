# SPDX-License-Identifier: GPL-3.0-only

include(rexlib_cuda_add_dependency)

# Makes the libcu++ of the CCCL in SOURCE_DIR available as CCCL::libcudacxx,
# as its installed package does.
#
#   rexlib_cuda_add_cccl(SOURCE_DIR <dir>)
#
# Only the headers of libcu++ are wanted, so CCCL's sources are left unbuilt
# and the target is defined here. Its directory is an ordinary one rather
# than a system one, as in CCCL's package: nvcc searches the toolkit's own
# headers before every system directory, and the toolkit's CCCL would be the
# one included.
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
endfunction()
