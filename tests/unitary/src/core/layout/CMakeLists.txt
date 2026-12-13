# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_axis_operands.cpp
		test_axis_values.cpp
		test_broadcast.cpp
		test_core_frame.cpp
		test_counter_layout.cpp
		test_dynamic_subscript.cpp
		test_index.cpp
		test_joint_cursor.cpp
		test_joint_layout.cpp
		test_joint_layout_builder.cpp
		test_own_core.cpp
		test_slice.cpp
		test_strided_axis.cpp
		test_strided_layout.cpp
)
