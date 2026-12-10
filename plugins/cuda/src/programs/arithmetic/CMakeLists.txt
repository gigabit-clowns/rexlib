# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		abs_launch_table.cu
		abs_program.cpp
		add_launch_table.cu
		add_program.cpp
		divide_launch_table.cu
		divide_program.cpp
		divmod_launch_table.cu
		divmod_program.cpp
		floor_divide_launch_table.cu
		floor_divide_program.cpp
		modulo_launch_table.cu
		modulo_program.cpp
		multiply_launch_table.cu
		multiply_program.cpp
		negate_launch_table.cu
		negate_program.cpp
		sign_launch_table.cu
		sign_program.cpp
		subtract_launch_table.cu
		subtract_program.cpp
)
