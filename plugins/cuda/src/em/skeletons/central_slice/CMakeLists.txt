# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		coarse_weight_probe.cpp
		coarse_weight_probe.cu
		prepare_slice_volume.cu
		prepared_volumes.cpp
		slice_extraction_keys.cpp
		slice_extraction_launch_table.cu
		slice_extraction_program.cpp
		slice_extraction_program_builder.cpp
		slice_insertion_gather_launch_table.cu
		slice_insertion_offsets.cpp
		slice_insertion_program.cpp
		slice_insertion_program_builder.cpp
		slice_matching_launch_table.cu
		slice_matching_layout.cpp
		slice_matching_program.cpp
		slice_matching_program_builder.cpp
		slice_samples.cpp
		slice_score_launch_table.cu
		slice_score_statistic.cpp
		slice_window_arguments.cpp
		volume_texture.cpp
)
