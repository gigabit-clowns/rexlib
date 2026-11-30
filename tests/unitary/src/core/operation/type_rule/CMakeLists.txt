# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_complex_type_transform.cpp
		test_fixed_type_transform.cpp
		test_inexact_type_transform.cpp
		test_operand_type_rule.cpp
		test_operation_data_types.cpp
		test_real_type_transform.cpp
		test_rule_type_dispatch.cpp
		test_same_type_transform.cpp
		test_type_pivot_descriptor.cpp
		test_type_pivot_descriptor_table.cpp
		test_type_rule_accessors.cpp
		test_type_rule_descriptor.cpp
		test_type_rule_descriptor_of.cpp
		test_type_rule_engine.cpp
		test_type_rule_interpreter.cpp
		test_type_rule_operand_types.cpp
		test_type_rule_pivots_in_domain.cpp
		test_type_rule_resolution.cpp
		test_type_rule_status.cpp
		test_type_slot_descriptor.cpp
		test_type_slot_descriptor_table.cpp
		test_type_transform.cpp
)
