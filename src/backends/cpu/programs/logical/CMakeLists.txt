# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-programs-obj
	PRIVATE
		is_finite_program.cpp
		is_inf_program.cpp
		is_nan_program.cpp
		logical_and_program.cpp
		logical_not_program.cpp
		logical_or_program.cpp
		logical_xor_program.cpp
)
