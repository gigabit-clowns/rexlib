// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>

#include <rexlib/core/operation/shape_rule/named_core.hpp>
#include <rexlib/core/operation/shape_rule/positive_extent_domain.hpp>

#include <type_traits>

using namespace rexlib;

namespace
{

struct test_axes
{
};

struct test_count
{
};

using matrix_product_rule = operand_shape_rule<
	type_list<extent_from_inputs<>, extent_from_inputs<>, extent_from_inputs<>>,
	type_list<core_dimensions<axis_same_as<0>, axis_same_as<2>>>,
	type_list<
		core_dimensions<axis_same_as<0>, axis_same_as<1>>,
		core_dimensions<axis_same_as<1>, axis_same_as<2>>
	>
>;

using reduction_rule = operand_shape_rule<
	type_list<>,
	type_list<core_dimensions<>>,
	type_list<core_dimensions<axis_run<>>>,
	named_core<test_axes>
>;

using sequence_rule = operand_shape_rule<
	type_list<extent_from_operation<test_count, positive_extent_domain>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	type_list<>
>;

using fixed_rule = operand_shape_rule<
	type_list<extent_fixed<3>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	type_list<core_dimensions<axis_same_as<0>>>
>;

using keyed_rule = operand_shape_rule<
	type_list<>,
	type_list<core_dimensions<axis_run<>>>,
	type_list<core_dimensions<axis_run<>>, core_dimensions<>>,
	named_core<test_axes>
>;

using leading_key_rule = operand_shape_rule<
	type_list<>,
	type_list<core_dimensions<axis_run<>>>,
	type_list<core_dimensions<>, core_dimensions<axis_run<>>>,
	named_core<test_axes>
>;

using elementwise_rule = operand_shape_rule<
	type_list<>,
	type_list<core_dimensions<>>,
	type_list<core_dimensions<>, core_dimensions<>>,
	trailing_core,
	output_batch::broadcast_target
>;

using accumulating_rule = operand_shape_rule<
	type_list<extent_from_inputs<>, extent_from_inputs<>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	type_list<
		core_dimensions<axis_same_as<0>>,
		core_dimensions<axis_same_as<1>>
	>,
	trailing_core,
	output_batch::accumulated
>;

using scalar_accumulating_rule = operand_shape_rule<
	type_list<extent_from_inputs<>>,
	type_list<core_dimensions<>>,
	type_list<core_dimensions<>, core_dimensions<axis_same_as<0>>>,
	trailing_core,
	output_batch::accumulated
>;

using bounded_rule = operand_shape_rule<
	type_list<
		extent_from_inputs<>,
		extent_from_operation_at_most<test_count, 0>
	>,
	type_list<core_dimensions<axis_same_as<1>>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	named_core<test_axes>
>;

} // anonymous namespace

TEST_CASE(
	"operand_shape_rule should count its extent variables and operands",
	"[operand_shape_rule]"
)
{
	STATIC_CHECK( matrix_product_rule::pivot_count == 3 );
	STATIC_CHECK( matrix_product_rule::output_count == 1 );
	STATIC_CHECK( matrix_product_rule::input_count == 2 );

	STATIC_CHECK( sequence_rule::pivot_count == 1 );
	STATIC_CHECK( sequence_rule::input_count == 0 );
}

TEST_CASE(
	"operand_shape_rule should place the core axes last and require exact "
	"output batches by default",
	"[operand_shape_rule]"
)
{
	STATIC_CHECK(
		std::is_same<
			matrix_product_rule::placement_type,
			trailing_core
		>::value
	);
	STATIC_CHECK( matrix_product_rule::batch == output_batch::exact );
	STATIC_CHECK(
		elementwise_rule::batch == output_batch::broadcast_target
	);
	STATIC_CHECK( accumulating_rule::batch == output_batch::accumulated );
	STATIC_CHECK_FALSE( accumulating_rule::requires_parameters );
	STATIC_CHECK(
		scalar_accumulating_rule::batch == output_batch::accumulated
	);
	STATIC_CHECK_FALSE( scalar_accumulating_rule::requires_parameters );
}

TEST_CASE(
	"operand_shape_rule should require parameters only when it reads values "
	"of the operation instance",
	"[operand_shape_rule]"
)
{
	STATIC_CHECK_FALSE( matrix_product_rule::requires_parameters );
	STATIC_CHECK_FALSE( elementwise_rule::requires_parameters );
	STATIC_CHECK( reduction_rule::requires_parameters );
	STATIC_CHECK( sequence_rule::requires_parameters );
}

TEST_CASE(
	"operand_shape_rule should not require parameters for an extent its "
	"declaration fixes",
	"[operand_shape_rule]"
)
{
	STATIC_CHECK( fixed_rule::pivot_count == 1 );
	STATIC_CHECK_FALSE( fixed_rule::requires_parameters );
}

TEST_CASE(
	"operand_shape_rule should admit an input without core axes under named "
	"placement",
	"[operand_shape_rule]"
)
{
	STATIC_CHECK( keyed_rule::input_count == 2 );
	STATIC_CHECK( keyed_rule::requires_parameters );
	STATIC_CHECK( leading_key_rule::input_count == 2 );
	STATIC_CHECK( leading_key_rule::requires_parameters );
}

TEST_CASE(
	"operand_shape_rule should admit an extent variable that another of its "
	"variables bounds",
	"[operand_shape_rule]"
)
{
	using bounding_type =
		type_list_element<0, bounded_rule::pivot_list_type>::type;
	using bounded_type =
		type_list_element<1, bounded_rule::pivot_list_type>::type;

	STATIC_CHECK( bounded_rule::pivot_count == 2 );
	STATIC_CHECK( bounded_rule::requires_parameters );
	STATIC_CHECK( bounding_type::upper_bound == no_extent_bound );
	STATIC_CHECK( bounded_type::upper_bound == 0 );
}
