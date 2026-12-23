// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <core/operation/shape_rule/shape_rule_engine.hpp>

#include <rexlib/core/operation/shape_rule/named_core.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

#include "fixtures/shape_rule_calls.hpp"

#include <stdexcept>
#include <vector>

using namespace rexlib;
using Catch::Matchers::ContainsSubstring;

namespace
{

using test::extent_list_type;
using test::make_shaped_operands;
using test::shape_rule_test_descriptor;
using test::shape_type;

using resolved_extents_type = shape_rule_resolution::extent_list_type;

struct test_axes
{
};

using cross_rule = operand_shape_rule<
	type_list<extent_fixed<3>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	type_list<
		core_dimensions<axis_same_as<0>>,
		core_dimensions<axis_same_as<0>>
	>,
	named_core<test_axes>
>;

using reduction_rule = operand_shape_rule<
	type_list<>,
	type_list<core_dimensions<>>,
	type_list<core_dimensions<axis_run<>>>,
	named_core<test_axes>
>;

using keyed_rule = operand_shape_rule<
	type_list<>,
	type_list<core_dimensions<axis_run<>>>,
	type_list<core_dimensions<axis_run<>>, core_dimensions<>>,
	named_core<test_axes>
>;

using leading_key_rule = operand_shape_rule<
	type_list<extent_fixed<3>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	type_list<core_dimensions<>, core_dimensions<axis_same_as<0>>>,
	named_core<test_axes>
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

using paired_accumulating_rule = operand_shape_rule<
	type_list<extent_from_inputs<>>,
	type_list<
		core_dimensions<axis_same_as<0>>,
		core_dimensions<axis_same_as<0>>
	>,
	type_list<
		core_dimensions<axis_same_as<0>>,
		core_dimensions<axis_same_as<0>>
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

using selecting_rule = operand_shape_rule<
	type_list<extent_from_inputs<>, extent_from_inputs<>>,
	type_list<core_dimensions<axis_same_as<1>>>,
	type_list<
		core_dimensions<axis_same_as<0>>,
		core_dimensions<axis_same_as<1>>
	>,
	named_core<test_axes>
>;

struct test_count
{
};

using bounded_rule = operand_shape_rule<
	type_list<
		extent_from_inputs<>,
		extent_from_operation_at_most<test_count, 0>
	>,
	type_list<core_dimensions<axis_same_as<1>>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	named_core<test_axes>
>;

using operation_bounded_rule = operand_shape_rule<
	type_list<
		extent_pivot<
			extent_pivot_source::inputs,
			void,
			any_extent_domain,
			1
		>,
		extent_from_operation<test_count>
	>,
	type_list<core_dimensions<axis_same_as<0>>>,
	type_list<core_dimensions<axis_same_as<0>>>,
	named_core<test_axes>
>;

shape_type resolve_bounded_output(
	const shape_rule_descriptor &rule,
	const shape_type &value,
	std::size_t count
)
{
	const extent_list_type axes = { 1 };
	const extent_list_type counts = { count };
	const auto inputs = make_shaped_operands({ value });
	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		rule,
		make_span(axes),
		make_span(counts),
		1,
		make_span(inputs)
	);
	return make_output_shape(rule, resolution, make_span(axes), false, 0);
}

const shape_rule_descriptor& selecting() noexcept
{
	return shape_rule_descriptor_of<selecting_rule>::get();
}

const shape_rule_descriptor& keyed() noexcept
{
	return shape_rule_descriptor_of<keyed_rule>::get();
}

resolved_extents_type resolve_keyed_batch(
	const extent_list_type &axes,
	const shape_type &value,
	const shape_type &key
)
{
	const auto inputs = make_shaped_operands({ value, key });
	return resolve_shape_rule(
		shape_rule_test_descriptor(),
		keyed(),
		make_span(axes),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	).get_batch();
}

const shape_rule_descriptor& cross() noexcept
{
	return shape_rule_descriptor_of<cross_rule>::get();
}

} // anonymous namespace

TEST_CASE(
	"check_shape_rule_instance should require every extent the rule reads",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 1 };
	const extent_list_type none;
	const extent_list_type fixed = { 3 };

	CHECK_NOTHROW(
		check_shape_rule_instance(
			shape_rule_test_descriptor(),
			cross(),
			make_span(axes),
			make_span(fixed)
		)
	);
	CHECK_THROWS_WITH(
		check_shape_rule_instance(
			shape_rule_test_descriptor(),
			cross(),
			make_span(axes),
			make_span(none)
		),
		ContainsSubstring("the operation supplies 0 extents, but its shape "
			"rule reads 1.")
	);
}

TEST_CASE(
	"resolve_shape_rule should resolve the batch and the extents",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 1 };
	const extent_list_type fixed = { 3 };
	const auto inputs = make_shaped_operands({ { 4, 3 }, { 1, 3 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		cross(),
		make_span(axes),
		make_span(fixed),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 4 } );
	CHECK( resolution.get_extent(0) == 3 );
	CHECK( resolution.get_run_extents().empty() );
	CHECK(
		make_output_shape(cross(), resolution, make_span(axes), false, 0) ==
		shape_type{ 4, 3 }
	);
}

TEST_CASE(
	"resolve_shape_rule should take the extents of a run from the first "
	"input carrying it",
	"[shape_rule_engine]"
)
{
	const auto &rule = shape_rule_descriptor_of<reduction_rule>::get();
	const extent_list_type axes = { 0, 2 };
	const auto inputs = make_shaped_operands({ { 5, 6, 7 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		rule,
		make_span(axes),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 6 } );
	CHECK( resolution.get_run_extents() == resolved_extents_type{ 5, 7 } );
	CHECK(
		make_output_shape(rule, resolution, make_span(axes), true, 0) ==
		shape_type{ 1, 6, 1 }
	);
}

TEST_CASE(
	"check_output_shapes should reject an output the inputs do not call for",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 1 };
	const extent_list_type fixed = { 3 };
	const auto inputs = make_shaped_operands({ { 4, 3 }, { 4, 3 } });
	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		cross(),
		make_span(axes),
		make_span(fixed),
		1,
		make_span(inputs)
	);
	const auto good = make_shaped_operands({ { 4, 3 } });
	const auto bad = make_shaped_operands({ { 4, 2 } });

	CHECK_NOTHROW(
		check_output_shapes(
			shape_rule_test_descriptor(),
			cross(),
			resolution,
			make_span(axes),
			false,
			make_span(good)
		)
	);
	CHECK_THROWS_WITH(
		check_output_shapes(
			shape_rule_test_descriptor(),
			cross(),
			resolution,
			make_span(axes),
			false,
			make_span(bad)
		),
		ContainsSubstring("output operand 'result' has shape (4, 2), but the "
			"inputs call for (4, 3).")
	);
}

TEST_CASE(
	"resolve_shape_rule should broadcast an input without core axes against "
	"the batch of the inputs carrying the named axes",
	"[shape_rule_engine]"
)
{
	const extent_list_type trailing = { 2, 3 };

	CHECK(
		resolve_keyed_batch(trailing, { 2, 3, 6, 7 }, {}) ==
		resolved_extents_type{ 2, 3 }
	);
	CHECK(
		resolve_keyed_batch(trailing, { 2, 3, 6, 7 }, { 3 }) ==
		resolved_extents_type{ 2, 3 }
	);
	CHECK(
		resolve_keyed_batch(trailing, { 2, 3, 6, 7 }, { 2, 1 }) ==
		resolved_extents_type{ 2, 3 }
	);
	CHECK(
		resolve_keyed_batch(trailing, { 1, 3, 6, 7 }, { 2, 3 }) ==
		resolved_extents_type{ 2, 3 }
	);
}

TEST_CASE(
	"resolve_shape_rule should align an input without core axes to the axes "
	"that are not named, wherever the named axes lie",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 0, 2 };
	const auto inputs = make_shaped_operands({ { 6, 5, 7 }, { 5 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		keyed(),
		make_span(axes),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 5 } );
	CHECK( resolution.get_run_extents() == resolved_extents_type{ 6, 7 } );
	CHECK(
		make_output_shape(keyed(), resolution, make_span(axes), false, 0) ==
		shape_type{ 6, 5, 7 }
	);
}

TEST_CASE(
	"resolve_shape_rule should report the axes of an input without core "
	"axes that does not broadcast",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 0, 2 };

	CHECK_THROWS_WITH(
		resolve_keyed_batch(axes, { 6, 5, 7 }, { 4 }),
		ContainsSubstring("input operands 'left' and 'right' do not "
			"broadcast together: axis 1 of the first has extent 5 and axis "
			"0 of the second has extent 4.")
	);
}

TEST_CASE(
	"resolve_shape_rule should reject an input without core axes that has "
	"more axes than the batch of the inputs carrying the named axes",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 1, 2 };

	CHECK_THROWS_WITH(
		resolve_keyed_batch(axes, { 5, 6, 7 }, { 2, 5 }),
		ContainsSubstring("input operand 'right' has 2 axes, but the inputs "
			"carrying the named axes have only 1 other axis for it to "
			"broadcast against.")
	);
	CHECK_THROWS_WITH(
		resolve_keyed_batch({ 0, 1 }, { 6, 7 }, { 5 }),
		ContainsSubstring("input operand 'right' has 1 axis, but the inputs "
			"carrying the named axes have only 0 other axes for it to "
			"broadcast against.")
	);
}

TEST_CASE(
	"check_shape_rule_instance should count the named axes against the first "
	"input carrying them",
	"[shape_rule_engine]"
)
{
	const auto &rule = shape_rule_descriptor_of<leading_key_rule>::get();
	const extent_list_type one = { 1 };
	const extent_list_type two = { 0, 1 };
	const extent_list_type fixed = { 3 };

	CHECK_NOTHROW(
		check_shape_rule_instance(
			shape_rule_test_descriptor(),
			rule,
			make_span(one),
			make_span(fixed)
		)
	);
	CHECK_THROWS_WITH(
		check_shape_rule_instance(
			shape_rule_test_descriptor(),
			rule,
			make_span(two),
			make_span(fixed)
		),
		ContainsSubstring("2 axes are named, but this operation acts along "
			"exactly 1 axis.")
	);
}

TEST_CASE(
	"resolve_shape_rule should give an accumulating output the batch of its "
	"accumulator",
	"[shape_rule_engine]"
)
{
	const auto &rule = shape_rule_descriptor_of<accumulating_rule>::get();
	const auto inputs = make_shaped_operands({ { 3, 1, 5 }, { 3, 4, 2 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		rule,
		span<const std::size_t>(),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 3, 4 } );
	CHECK( resolution.get_accumulator_batch(0) == resolved_extents_type{ 3, 1 } );
	CHECK(
		make_output_shape(
			rule,
			resolution,
			span<const std::size_t>(),
			false,
			0
		) ==
		shape_type{ 3, 1, 5 }
	);
}

TEST_CASE(
	"resolve_shape_rule should give an accumulator without batch axes an "
	"output without them",
	"[shape_rule_engine]"
)
{
	const auto &rule = shape_rule_descriptor_of<accumulating_rule>::get();
	const auto inputs = make_shaped_operands({ { 5 }, { 3, 4, 2 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		rule,
		span<const std::size_t>(),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 3, 4 } );
	CHECK( resolution.get_accumulator_batch(0).empty() );
	CHECK(
		make_output_shape(
			rule,
			resolution,
			span<const std::size_t>(),
			false,
			0
		) ==
		shape_type{ 5 }
	);
}

TEST_CASE(
	"resolve_shape_rule should give an output without core axes the batch of "
	"its accumulator",
	"[shape_rule_engine]"
)
{
	const auto &rule =
		shape_rule_descriptor_of<scalar_accumulating_rule>::get();
	const auto inputs = make_shaped_operands({ { 3, 1 }, { 3, 4, 2 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		rule,
		span<const std::size_t>(),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 3, 4 } );
	CHECK( resolution.get_accumulator_batch(0) == resolved_extents_type{ 3, 1 } );
	CHECK(
		make_output_shape(
			rule,
			resolution,
			span<const std::size_t>(),
			false,
			0
		) ==
		shape_type{ 3, 1 }
	);
}

TEST_CASE(
	"resolve_shape_rule should give an accumulator without axes an output "
	"without them",
	"[shape_rule_engine]"
)
{
	const auto &rule =
		shape_rule_descriptor_of<scalar_accumulating_rule>::get();
	const auto inputs = make_shaped_operands({ {}, { 3, 4, 2 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		rule,
		span<const std::size_t>(),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 3, 4 } );
	CHECK( resolution.get_accumulator_batch(0).empty() );
	CHECK(
		make_output_shape(
			rule,
			resolution,
			span<const std::size_t>(),
			false,
			0
		).empty()
	);
}

TEST_CASE(
	"resolve_shape_rule should bind the extent of each input along a named "
	"axis to its own variable",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 1 };
	const auto inputs = make_shaped_operands({ { 4, 7, 2 }, { 4, 3, 2 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		selecting(),
		make_span(axes),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 4, 2 } );
	CHECK( resolution.get_extent(0) == 7 );
	CHECK( resolution.get_extent(1) == 3 );
	CHECK(
		make_output_shape(selecting(), resolution, make_span(axes), false, 0)
		== shape_type{ 4, 3, 2 }
	);
}

TEST_CASE(
	"resolve_shape_rule should broadcast the other axes of inputs that "
	"differ along a named axis",
	"[shape_rule_engine]"
)
{
	const extent_list_type axes = { 1 };
	const auto inputs = make_shaped_operands({ { 7, 1 }, { 4, 3, 2 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		selecting(),
		make_span(axes),
		span<const std::size_t>(),
		1,
		make_span(inputs)
	);

	CHECK( resolution.get_batch() == resolved_extents_type{ 4, 2 } );
	CHECK( resolution.get_extent(0) == 7 );
	CHECK( resolution.get_extent(1) == 3 );
}

TEST_CASE(
	"resolve_shape_rule should admit an extent up to the variable that "
	"bounds it",
	"[shape_rule_engine]"
)
{
	const auto &rule = shape_rule_descriptor_of<bounded_rule>::get();

	CHECK( resolve_bounded_output(rule, { 4, 5 }, 0) == shape_type{ 4, 0 } );
	CHECK( resolve_bounded_output(rule, { 4, 5 }, 3) == shape_type{ 4, 3 } );
	CHECK( resolve_bounded_output(rule, { 4, 5 }, 5) == shape_type{ 4, 5 } );
	CHECK( resolve_bounded_output(rule, { 4, 0 }, 0) == shape_type{ 4, 0 } );
}

TEST_CASE(
	"resolve_shape_rule should reject an extent the operation fixes above "
	"the input extent that bounds it",
	"[shape_rule_engine]"
)
{
	const auto &rule = shape_rule_descriptor_of<bounded_rule>::get();

	CHECK_THROWS_WITH(
		resolve_bounded_output(rule, { 4, 5 }, 7),
		ContainsSubstring("the operation fixes an extent of 7, but this "
			"operation requires at most 5, the extent of axis 1 of input "
			"operand 'left'.")
	);
	CHECK_THROWS_AS(
		resolve_bounded_output(rule, { 4, 0 }, 1),
		std::invalid_argument
	);
}

TEST_CASE(
	"resolve_shape_rule should reject an input extent above the extent of "
	"the operation that bounds it",
	"[shape_rule_engine]"
)
{
	const auto &rule =
		shape_rule_descriptor_of<operation_bounded_rule>::get();

	CHECK( resolve_bounded_output(rule, { 4, 5 }, 5) == shape_type{ 4, 5 } );
	CHECK_THROWS_WITH(
		resolve_bounded_output(rule, { 4, 7 }, 5),
		ContainsSubstring("axis 1 of input operand 'left' has extent 7, but "
			"this operation requires at most 5, which the operation fixes.")
	);
}

TEST_CASE(
	"resolve_shape_rule should give each of two accumulators with the same "
	"batch axes an output of its shape",
	"[shape_rule_engine]"
)
{
	const auto &rule =
		shape_rule_descriptor_of<paired_accumulating_rule>::get();
	const auto inputs = make_shaped_operands({ { 3, 1, 5 }, { 3, 1, 5 } });

	const auto resolution = resolve_shape_rule(
		shape_rule_test_descriptor(),
		rule,
		span<const std::size_t>(),
		span<const std::size_t>(),
		2,
		make_span(inputs)
	);

	CHECK( resolution.get_accumulator_batch(0) == resolved_extents_type{ 3, 1 } );
	CHECK( resolution.get_accumulator_batch(1) == resolved_extents_type{ 3, 1 } );
}

TEST_CASE(
	"resolve_shape_rule should reject accumulators whose batch axes differ",
	"[shape_rule_engine]"
)
{
	const auto &rule =
		shape_rule_descriptor_of<paired_accumulating_rule>::get();
	const auto resolve = [&rule] (
		const std::vector<operand_specification> &inputs
	)
	{
		resolve_shape_rule(
			shape_rule_test_descriptor(),
			rule,
			span<const std::size_t>(),
			span<const std::size_t>(),
			2,
			make_span(inputs)
		);
	};

	CHECK_THROWS_WITH(
		resolve(make_shaped_operands({ { 2, 5 }, { 5 } })),
		ContainsSubstring("input operands 'left' and 'right' accumulate the "
			"outputs and need the same batch axes, but theirs have the "
			"shapes (2) and ().")
	);
	CHECK_THROWS_WITH(
		resolve(make_shaped_operands({ { 5 }, { 2, 5 } })),
		ContainsSubstring("but theirs have the shapes () and (2).")
	);
	CHECK_THROWS_WITH(
		resolve(make_shaped_operands({ { 1, 2, 5 }, { 2, 5 } })),
		ContainsSubstring("but theirs have the shapes (1, 2) and (2).")
	);
	CHECK_THROWS_AS(
		resolve(make_shaped_operands({ { 2, 5 }, { 5 } })),
		std::invalid_argument
	);
}
