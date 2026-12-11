# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		all_launch_table.cu
		all_program.cpp
		amax_launch_table.cu
		amax_program.cpp
		amin_launch_table.cu
		amin_program.cpp
		any_launch_table.cu
		any_program.cpp
		argmax_launch_table.cu
		argmax_program.cpp
		argmin_launch_table.cu
		argmin_program.cpp
		count_nonzero_launch_table.cu
		count_nonzero_program.cpp
		logsumexp_launch_table.cu
		logsumexp_program.cpp
		mean_launch_table.cu
		mean_program.cpp
		product_launch_table.cu
		product_program.cpp
		sum_launch_table.cu
		sum_program.cpp
)
