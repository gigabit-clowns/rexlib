# SPDX-License-Identifier: GPL-3.0-only

# Sets the warnings every target of this project is built with, so that the
# plugin and the suites are held to one standard rather than two. With
# REXLIB_CUDA_WARNINGS_AS_ERRORS they fail the build.
function(rexlib_cuda_enable_warnings TARGET)
	if(MSVC)
		target_compile_options(
			${TARGET}
			PRIVATE
				/W4
				$<$<BOOL:${REXLIB_CUDA_WARNINGS_AS_ERRORS}>:/WX>
		)
	elseif(REXLIB_CUDA_SPIKE_WARNINGS STREQUAL "per-language")
		# A0 spike: -Wpedantic kept away from nvcc, whose generated source
		# cannot pass it, and nvcc's own -Werror, which takes a value.
		set(as_errors "$<BOOL:${REXLIB_CUDA_WARNINGS_AS_ERRORS}>")
		set(cxx_errors "$<AND:${as_errors},$<COMPILE_LANGUAGE:CXX>>")
		set(cuda_errors "$<AND:${as_errors},$<COMPILE_LANGUAGE:CUDA>>")
		target_compile_options(
			${TARGET}
			PRIVATE
				-Wall
				-Wextra
				-Wundef
				$<$<COMPILE_LANGUAGE:CXX>:-Wpedantic>
				$<${cxx_errors}:-Werror>
				"$<${cuda_errors}:SHELL:-Werror all-warnings>"
				$<${cuda_errors}:-Xcompiler=-Werror>
		)
	else()
		target_compile_options(
			${TARGET}
			PRIVATE
				-Wall
				-Wextra
				-Wpedantic
				-Wundef
				$<$<BOOL:${REXLIB_CUDA_WARNINGS_AS_ERRORS}>:-Werror>
		)
	endif()
endfunction()
