// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/operation/type_rule/type_rule_alternatives.hpp>

#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>

#include <type_traits>

using namespace rexlib;

namespace
{

using same_rule = operand_type_rule<
	type_list<pivot_from_input<0>>,
	type_list<slot_same_as<0>>,
	type_list<slot_same_as<0>, slot_same_as<0>>
>;

using real_rule = operand_type_rule<
	type_list<pivot_from_input<0, complex_type_domain>>,
	type_list<slot_same_as<0>>,
	type_list<slot_same_as<0>, slot_real_of<0>>
>;

using either_rule = type_rule_alternatives<same_rule, real_rule>;

} // anonymous namespace

TEST_CASE(
	"type_rule_alternatives should have the operands of its rules",
	"[type_rule_alternatives]"
)
{
	STATIC_CHECK( either_rule::output_count == 1 );
	STATIC_CHECK( either_rule::input_count == 2 );
	STATIC_CHECK_FALSE( either_rule::requires_parameters );
	STATIC_CHECK(
		std::is_same<
			either_rule::alternative_list_type,
			type_list<same_rule, real_rule>
		>::value
	);
}

TEST_CASE(
	"type_rule_alternatives should read nothing from the operation",
	"[type_rule_alternatives]"
)
{
	STATIC_CHECK(
		type_rule_accessors<either_rule>::operation_pivot_count == 0
	);
	CHECK(
		type_rule_accessors<either_rule>::get_operation_data_types(0).empty()
	);
}
