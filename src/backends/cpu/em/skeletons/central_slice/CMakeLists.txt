# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-cpu-obj
	PRIVATE
		prepared_slice_volumes.cpp
		row_interval.cpp
		slice_disc.cpp
		slice_entry.cpp
		slice_frame.cpp
		slice_insertion_operand_cores.cpp
		slice_insertion_tuning.cpp
		slice_matching_operand_cores.cpp
		slice_matching_tuning.cpp
		slice_shell_map.cpp
		spectrum_transfer_table.cpp
		tile_claim_order.cpp
		volume_tile.cpp
		volume_tiling.cpp
)
