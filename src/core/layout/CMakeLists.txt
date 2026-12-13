# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-core-obj
	PRIVATE
		axis_operands.cpp
		broadcast.cpp
		broadcast_error.cpp
		core_frame.cpp
		counter_layout.cpp
		index.cpp
		joint_cursor.cpp
		joint_layout.cpp
		joint_layout_builder.cpp
		own_core.cpp
		strided_layout.cpp
)
