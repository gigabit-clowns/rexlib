# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_axis_element_count.cpp
		test_axis_selection.cpp
		test_reduction_axes.cpp
		test_restored_signal_axes.cpp
		test_sequence_length.cpp
		test_signal_extent.cpp
)
