# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-obj
	PRIVATE
		accumulation_frame.cpp
		prepared_slice_volumes.cpp
		row_interval.cpp
		slice_disc.cpp
		slice_entry.cpp
		slice_frame.cpp
		slice_insertion_layout_plan.cpp
		slice_insertion_tuning.cpp
		slice_matching_layout_plan.cpp
		slice_matching_tuning.cpp
		slice_shell_map.cpp
		tile_claim_order.cpp
		volume_tile.cpp
		volume_tiling.cpp
)
