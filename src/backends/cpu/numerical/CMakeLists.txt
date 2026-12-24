# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-obj
	PRIVATE
		elementary_run_functions.cpp
)

# A product and a sum are fused where the source fuses them and nowhere
# else, so that every copy the compiler makes of an expression rounds alike.
if(NOT MSVC)
	set_source_files_properties(
		elementary_run_functions.cpp
		TARGET_DIRECTORY rexlib-cpu-obj
		PROPERTIES
			COMPILE_OPTIONS -ffp-contract=off
	)
endif()
