# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cuda-objects
	PRIVATE
		fourier_passes.cpp
		fourier_plan.cpp
		fourier_scale_launch_table.cu
		fourier_transform_geometry.cpp
)
