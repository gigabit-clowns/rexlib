# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		slice_matching_test_support.cpp
		test_coarse_weight_probe.cpp
		test_prepare_slice_volume.cpp
		test_prepared_volumes.cpp
		test_slice_extraction_keys.cpp
		test_slice_extraction_launchers.cpp
		test_slice_extraction_program.cpp
		test_slice_insertion_geometry.cpp
		test_slice_insertion_offsets.cpp
		test_slice_matching_launchers.cpp
		test_slice_matching_layout.cpp
		test_slice_matching_program.cpp
		test_slice_samples.cpp
		test_slice_shell_program.cpp
		test_slice_voxel_gather.cpp
		test_slice_window_arguments.cpp
		test_volume_texture.cpp
)
