# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-unitary-tests
	PRIVATE
		test_prepare_slice_volume.cpp
		test_prepared_volumes.cpp
		test_slice_extraction_launchers.cpp
		test_volume_texture.cpp
)
