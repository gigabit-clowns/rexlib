# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-programs-obj
	PRIVATE
		abs2_program.cpp
		cbrt_program.cpp
		exp2_program.cpp
		exp_program.cpp
		expm1_program.cpp
		log10_program.cpp
		log1p_program.cpp
		log2_program.cpp
		log_program.cpp
		power_program.cpp
		reciprocal_program.cpp
		sqrt_program.cpp
		square_program.cpp
)

add_subdirectory(softmax)
