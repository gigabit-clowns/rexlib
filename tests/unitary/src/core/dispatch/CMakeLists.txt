# SPDX-License-Identifier: GPL-3.0-only

target_sources(
	rexlib-unitary-tests
	PRIVATE
		test_admitted_operands.cpp
		test_eager_dispatcher.cpp
		test_execute.cpp
		test_execution_context.cpp
		test_operand_descriptor.cpp
		test_output_core_frame.cpp
		test_program_builder_registration.cpp
		test_program_builder_registry.cpp
		test_program_cache.cpp
		test_program_service.cpp
		test_rule_program_builder.cpp
		test_typed_program_cache_key.cpp
)
