// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/operation/type_rule/type_rule_descriptor_table.hpp>

#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>
#include <rexlib/core/operation/type_rule/type_rule_descriptor_of.hpp>

using namespace rexlib;

namespace
{

using unary_rule = operand_type_rule<
	type_list<pivot_from_input<0>>,
	type_list<slot_same_as<0>>,
	type_list<slot_same_as<0>>
>;

using binary_rule = operand_type_rule<
	type_list<pivot_from_input<1>>,
	type_list<slot_same_as<0>>,
	type_list<slot_real_of<0>, slot_same_as<0>>
>;

} // anonymous namespace

TEST_CASE(
	"type_rule_descriptor_table should lower every rule in order",
	"[type_rule_descriptor_table]"
)
{
	using table = type_rule_descriptor_table<
		type_list<binary_rule, unary_rule>
	>;

	const auto rules = table::get();
	REQUIRE( rules.size() == 2 );

	const auto &binary = type_rule_descriptor_of<binary_rule>::get();
	const auto &unary = type_rule_descriptor_of<unary_rule>::get();
	CHECK( rules[0].get_pivots().data() == binary.get_pivots().data() );
	CHECK( rules[0].get_input_slots().size() == 2 );
	CHECK( rules[1].get_pivots().data() == unary.get_pivots().data() );
	CHECK( rules[1].get_input_slots().size() == 1 );
	CHECK( table::get().data() == rules.data() );
}

TEST_CASE(
	"type_rule_descriptor_table of a rule without alternatives should hold "
	"that rule",
	"[type_rule_descriptor_table]"
)
{
	const auto rules =
		type_rule_descriptor_table<unary_rule::alternative_list_type>::get();

	REQUIRE( rules.size() == 1 );
	CHECK(
		rules[0].get_pivots().data() ==
		type_rule_descriptor_of<unary_rule>::get().get_pivots().data()
	);
}
