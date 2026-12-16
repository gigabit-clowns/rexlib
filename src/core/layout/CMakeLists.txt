# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-core-obj
	PRIVATE
		accumulation_frame.cpp
		axis_operands.cpp
		batch_frame.cpp
		batch_prefix.cpp
		broadcast.cpp
		broadcast_error.cpp
		core_frame.cpp
		counter_layout.cpp
		index.cpp
		joint_cursor.cpp
		joint_layout.cpp
		joint_layout_builder.cpp
		operand_core.cpp
		own_core.cpp
		strided_layout.cpp
)
