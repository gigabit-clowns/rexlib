# SPDX-License-Identifier: GPL-3.0-only

# Sets the warnings every target of this project is built with, so that the
# plugin and the suites are held to one standard rather than two. With
# REXLIB_CUDA_WARNINGS_AS_ERRORS they fail the build: in CUDA sources both
# nvcc's warnings and the host compiler's. CUDA sources go without
# -Wpedantic, and without -Wundef, which CCCL's headers raise.
function(rexlib_cuda_enable_warnings TARGET)
	set_target_properties(
		${TARGET}
		PROPERTIES
			COMPILE_WARNING_AS_ERROR ${REXLIB_CUDA_WARNINGS_AS_ERRORS}
	)

	set(as_errors $<BOOL:${REXLIB_CUDA_WARNINGS_AS_ERRORS}>)
	if(MSVC)
		target_compile_options(
			${TARGET}
			PRIVATE
				$<$<COMPILE_LANGUAGE:CXX>:/W4>
				$<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/W4>
				$<$<AND:$<COMPILE_LANGUAGE:CUDA>,${as_errors}>:-Xcompiler=/WX>
		)
	else()
		target_compile_options(
			${TARGET}
			PRIVATE
				$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic;-Wundef>
				$<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=-Wall,-Wextra>
				$<$<AND:$<COMPILE_LANGUAGE:CUDA>,${as_errors}>:-Xcompiler=-Werror>
		)
	endif()
endfunction()
