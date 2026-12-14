# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		prepare_slice_volume.cu
		prepared_volumes.cpp
		volume_texture.cpp
)
