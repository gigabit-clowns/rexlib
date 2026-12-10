# SPDX-License-Identifier: GPL-3.0-only

# rexlib's portable code is compiled for the device in the plugin's CUDA
# sources. Where such code calls a function that is not marked for the
# device, nvcc only warns, and says nothing at all when the call is in a
# system header, as the headers of an imported target are; the kernel it
# then compiles computes garbage. Two things make the call an error instead.

# The options of nvcc that turn into errors its warnings of a call to a
# function not marked for the device, from a function marked for the host
# and the device (20011) and from one marked for the device (20014). For the
# CUDA sources of every target that compiles portable code.
set(REXLIB_CUDA_DEVICE_RULE_OPTIONS --diag-error=20011,20014)

# Stops treating rexlib's headers as system headers, and fails the
# configuration unless the compiler then rejects a kernel that breaks the
# rules of the device inside one of them. Call it once rexlib is found and
# CUDA is enabled.
function(rexlib_cuda_hold_portable_code_to_device_rules)
	# IMPORTED_NO_SYSTEM is what CMake 3.24 reads, and SYSTEM what the
	# versions from 3.25 on prefer.
	set_target_properties(
		rexlib::rexlib
		PROPERTIES
			IMPORTED_NO_SYSTEM ON
			SYSTEM OFF
	)

	if(DEFINED CACHE{REXLIB_CUDA_PORTABLE_CODE_HELD_TO_DEVICE_RULES})
		return()
	endif()

	set(
		source
		${PROJECT_SOURCE_DIR}/cmake/checks/portable_code_device_rules.cu
	)
	# Only compiled: a static library links nothing. The project of the
	# check enables CUDA alone, which does not look for the archiver.
	set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
	set(archiver -DCMAKE_AR=${CMAKE_AR} -DCMAKE_RANLIB=${CMAKE_RANLIB})
	message(CHECK_START "Checking that portable code is held to device rules")
	# The control: the same kernel compiles once the function is marked.
	try_compile(
		compiles_marked
		${PROJECT_BINARY_DIR}/CMakeFiles/device_rules/marked
		SOURCES ${source}
		CMAKE_FLAGS ${archiver}
		COMPILE_DEFINITIONS
			-DREXLIB_CUDA_CHECK_MARKED
			${REXLIB_CUDA_DEVICE_RULE_OPTIONS}
		LINK_LIBRARIES rexlib::rexlib
		OUTPUT_VARIABLE marked_output
		CUDA_STANDARD 17
		CUDA_STANDARD_REQUIRED ON
	)
	try_compile(
		compiles_unmarked
		${PROJECT_BINARY_DIR}/CMakeFiles/device_rules/unmarked
		SOURCES ${source}
		CMAKE_FLAGS ${archiver}
		COMPILE_DEFINITIONS ${REXLIB_CUDA_DEVICE_RULE_OPTIONS}
		LINK_LIBRARIES rexlib::rexlib
		OUTPUT_VARIABLE unmarked_output
		CUDA_STANDARD 17
		CUDA_STANDARD_REQUIRED ON
	)
	# try_compile caches its results, which would then outlive what they
	# were found for.
	set(is_marked_compiled ${compiles_marked})
	set(is_unmarked_compiled ${compiles_unmarked})
	unset(compiles_marked CACHE)
	unset(compiles_unmarked CACHE)

	if(NOT is_marked_compiled)
		message(CHECK_FAIL "failed")
		message(
			FATAL_ERROR
			"The check of the device rules does not compile even when it "
			"follows them:\n${marked_output}"
		)
	endif()
	if(is_unmarked_compiled)
		message(CHECK_FAIL "no")
		message(
			FATAL_ERROR
			"The CUDA compiler accepts a call from rexlib's portable code to "
			"a function that is not marked for the device, so a kernel could "
			"compute garbage unnoticed. rexlib's headers must not be system "
			"headers for the CUDA sources, and "
			"${REXLIB_CUDA_DEVICE_RULE_OPTIONS} must reach nvcc."
		)
	endif()

	message(CHECK_PASS "yes")
	set(
		REXLIB_CUDA_PORTABLE_CODE_HELD_TO_DEVICE_RULES ON
		CACHE INTERNAL
		"Whether the CUDA compiler rejects portable code that breaks the \
rules of the device"
	)
endfunction()
