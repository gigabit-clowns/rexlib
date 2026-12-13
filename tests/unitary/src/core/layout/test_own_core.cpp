// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <core/layout/own_core.hpp>

#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;
using stride_list_type = std::vector<std::ptrdiff_t>;

strided_layout make_contiguous(const extent_list_type &extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

extent_list_type get_extents(const strided_layout &layout)
{
	extent_list_type extents;
	layout.get_extents(extents);
	return extents;
}

stride_list_type get_strides(const strided_layout &layout)
{
	stride_list_type strides;
	layout.get_strides(strides);
	return strides;
}

// An input with a core of four trailing axes of its own.
using four_axis_core_rule = operand_shape_rule<
	type_list<
		extent_from_inputs<>,
		extent_from_inputs<>,
		extent_from_inputs<>,
		extent_from_inputs<>
	>,
	type_list<core_dimensions<>>,
	type_list<
		core_dimensions<
			axis_same_as<0>,
			axis_same_as<1>,
			axis_same_as<2>,
			axis_same_as<3>
		>
	>,
	trailing_core
>;

// A frame of 5 x 3 x 2 elements whose core axis is the middle one.
core_frame make_named_frame()
{
	const extent_list_type axes = { 1 };
	return core_frame({ 5, 3, 2 }, make_span(axes));
}

} // anonymous namespace

TEST_CASE(
	"split_own_core should take a core from the trailing axes of an input",
	"[own_core]"
)
{
	// Batches of four matrices of 3 x 7 elements, in a product of matrices.
	const auto cores =
		shape_rule_descriptor_of<ops::matrix_multiply_shape_rule>::get()
			.get_input_cores();
	const extent_list_type extents = { 4, 3, 7 };
	const stride_list_type strides = { 21, 7, 1 };
	const auto layout = strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		9
	);

	strided_layout own_core;
	const auto batch = split_own_core(
		make_trailing_core_frame({ 4, 3, 2 }, 2),
		layout,
		cores[0],
		core_placement::trailing,
		own_core
	);

	REQUIRE( own_core.get_rank() == 2 );
	CHECK( get_extents(own_core)[0] == 3 );
	CHECK( get_extents(own_core)[1] == 7 );
	CHECK( get_strides(own_core)[0] == 7 );
	CHECK( get_strides(own_core)[1] == 1 );
	CHECK( get_extents(batch) == extent_list_type{ 4 } );
	CHECK( get_strides(batch) == stride_list_type{ 21 } );
	CHECK( batch.get_offset() == 9 );
}

TEST_CASE(
	"split_own_core should take a core from the named axes of the frame",
	"[own_core]"
)
{
	// Lines of seven values along the middle axis.
	const auto cores =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get()
			.get_input_cores();
	const extent_list_type extents = { 5, 7, 2 };
	const stride_list_type strides = { 14, 2, 1 };
	const auto layout = strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		3
	);

	strided_layout own_core;
	const auto batch = split_own_core(
		make_named_frame(),
		layout,
		cores[0],
		core_placement::named,
		own_core
	);

	REQUIRE( own_core.get_rank() == 1 );
	CHECK( get_extents(own_core)[0] == 7 );
	CHECK( get_strides(own_core)[0] == 2 );
	CHECK( get_extents(batch) == extent_list_type{ 5, 2 } );
	CHECK( get_strides(batch) == stride_list_type{ 14, 1 } );
	CHECK( batch.get_offset() == 3 );
}

TEST_CASE(
	"split_own_core should align an input with fewer axes to the end of "
	"the frame",
	"[own_core]"
)
{
	const auto cores =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get()
			.get_input_cores();

	strided_layout own_core;
	const auto batch = split_own_core(
		make_named_frame(),
		make_contiguous({ 7, 2 }),
		cores[0],
		core_placement::named,
		own_core
	);

	REQUIRE( own_core.get_rank() == 1 );
	CHECK( get_extents(own_core)[0] == 7 );
	CHECK( get_strides(own_core)[0] == 2 );
	// The axis the input does not reach has one element.
	CHECK( get_extents(batch) == extent_list_type{ 1, 2 } );
	CHECK( get_strides(batch) == stride_list_type{ 0, 1 } );
}

TEST_CASE(
	"split_own_core should leave every axis of an input whose core has no "
	"axes as a batch axis",
	"[own_core]"
)
{
	// The key of a keyed operation: one value per batch element.
	const auto cores =
		shape_rule_descriptor_of<ops::keyed_axiswise_shape_rule>::get()
			.get_input_cores();
	const auto placement = GENERATE(
		core_placement::named,
		core_placement::trailing
	);

	strided_layout own_core;
	const auto batch = split_own_core(
		make_named_frame(),
		make_contiguous({ 5, 2 }),
		cores[1],
		placement,
		own_core
	);

	CHECK( own_core.get_rank() == 0 );
	CHECK( get_extents(batch) == extent_list_type{ 5, 2 } );
	CHECK( get_strides(batch) == stride_list_type{ 2, 1 } );
}

TEST_CASE(
	"split_own_core should reject an input that does not have the axes of "
	"its core",
	"[own_core]"
)
{
	const auto named_cores =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get()
			.get_input_cores();
	const auto trailing_cores =
		shape_rule_descriptor_of<ops::matrix_multiply_shape_rule>::get()
			.get_input_cores();
	strided_layout own_core;

	// One axis does not reach the middle axis of the frame.
	CHECK_THROWS_AS(
		split_own_core(
			make_named_frame(),
			make_contiguous({ 2 }),
			named_cores[0],
			core_placement::named,
			own_core
		),
		std::invalid_argument
	);
	// A core of two axes on the one axis the frame names.
	CHECK_THROWS_AS(
		split_own_core(
			make_named_frame(),
			make_contiguous({ 5, 7, 2 }),
			trailing_cores[0],
			core_placement::named,
			own_core
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		split_own_core(
			make_trailing_core_frame({ 4, 3, 2 }, 2),
			make_contiguous({ 7 }),
			trailing_cores[0],
			core_placement::trailing,
			own_core
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"split_own_core should reject a core led by a run of axes",
	"[own_core]"
)
{
	const auto cores =
		shape_rule_descriptor_of<ops::keyed_axiswise_shape_rule>::get()
			.get_input_cores();
	const auto placement = GENERATE(
		core_placement::named,
		core_placement::trailing
	);
	strided_layout own_core;

	CHECK_THROWS_AS(
		split_own_core(
			make_named_frame(),
			make_contiguous({ 5, 3, 2 }),
			cores[0],
			placement,
			own_core
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"split_own_core should take a core of any number of axes, at offset "
	"zero",
	"[own_core]"
)
{
	// A batch of two cores of 2 x 3 x 4 x 5 elements, at an offset.
	const extent_list_type extents = { 2, 2, 3, 4, 5 };
	const stride_list_type strides = { 120, 60, 20, 5, 1 };
	const auto layout = strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		7
	);
	const auto cores =
		shape_rule_descriptor_of<four_axis_core_rule>::get()
			.get_input_cores();
	strided_layout own_core;

	const auto batch = split_own_core(
		make_named_frame(),
		layout,
		cores[0],
		core_placement::trailing,
		own_core
	);

	CHECK( get_extents(own_core) == extent_list_type{ 2, 3, 4, 5 } );
	CHECK( get_strides(own_core) == stride_list_type{ 60, 20, 5, 1 } );
	CHECK( own_core.get_offset() == 0 );
	CHECK( get_extents(batch) == extent_list_type{ 2 } );
	CHECK( get_strides(batch) == stride_list_type{ 120 } );
	CHECK( batch.get_offset() == 7 );
}
