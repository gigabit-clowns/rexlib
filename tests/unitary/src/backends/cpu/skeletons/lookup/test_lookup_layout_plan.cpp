// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/lookup/lookup_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using offset_list_type = std::vector<std::ptrdiff_t>;

operand_descriptor describe(
	std::vector<std::size_t> extents,
	numerical_type data_type = numerical_type::float32
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		data_type,
		nullptr
	);
}

// Images, and a pair of coefficients per image: a core of their own on
// their trailing axis.
using scaled_image_rule = operand_shape_rule<
	type_list<extent_from_inputs<>, extent_from_inputs<>, extent_fixed<2>>,
	type_list<core_dimensions<axis_same_as<0>, axis_same_as<1>>>,
	type_list<
		core_dimensions<axis_same_as<0>, axis_same_as<1>>,
		core_dimensions<axis_same_as<2>>
	>,
	trailing_core
>;

// The offset of every operand at every element of a layout.
std::vector<offset_list_type> list_offsets(const joint_layout &layout)
{
	const auto extents = layout.get_extents();
	const auto count = layout.compute_element_count();

	std::vector<offset_list_type> result(count);
	for (std::size_t op = 0; op < layout.get_number_of_operands(); ++op)
	{
		const auto strides = layout.get_strides(op);
		for (std::size_t element = 0; element < count; ++element)
		{
			auto offset = layout.get_offset(op);
			auto rest = element;
			for (std::size_t axis = 0; axis < extents.size(); ++axis)
			{
				offset += static_cast<std::ptrdiff_t>(rest % extents[axis]) *
					strides[axis];
				rest /= extents[axis];
			}
			result[element].push_back(offset);
		}
	}
	return result;
}

// A plan of lines of values along the middle axis of 5 x 3 x 2 positions.
lookup_layout_plan plan_lines(const operand_descriptor &values)
{
	const std::array<operand_descriptor, 1> outputs = {{
		describe({ 5, 3, 2 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		values,
		describe({ 5, 3, 2 }, numerical_type::int64)
	}};
	const auto &rule =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get();
	const std::array<std::size_t, 1> walked = {{ 1 }};
	const std::vector<std::size_t> axes = { 1 };

	return lookup_layout_plan(
		core_frame({ 5, 3, 2 }, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(walked)
	);
}

} // anonymous namespace

TEST_CASE(
	"lookup_layout_plan should place an input with a core of its own at the "
	"start of that core, at every element",
	"[lookup_layout_plan]"
)
{
	const auto plan = plan_lines(describe({ 5, 7, 2 }));

	const auto &values = plan.get_input_core(0);
	REQUIRE( values.get_rank() == 1 );
	CHECK( values.get_extent(0) == 7 );
	CHECK( values.get_stride(0) == 2 );
	CHECK( plan.get_input_core(1).get_rank() == 0 );

	// The output, the values and the positions at the element (i, j, k).
	const auto &layout = plan.get_layout();
	REQUIRE( layout.get_number_of_operands() == 3 );
	const auto elements = list_offsets(layout);
	REQUIRE( elements.size() == 30 );
	std::vector<bool> visited(30, false);
	for (const auto &offsets : elements)
	{
		const auto i = offsets[0] / 6;
		const auto k = offsets[0] % 2;
		CHECK( offsets[1] == 14 * i + k );
		CHECK( offsets[2] == offsets[0] );
		visited[static_cast<std::size_t>(offsets[0])] = true;
	}
	CHECK( visited == std::vector<bool>(30, true) );
}

TEST_CASE(
	"lookup_layout_plan should broadcast the batch axes of an input with a "
	"core of its own",
	"[lookup_layout_plan]"
)
{
	// One line of seven values for every batch element.
	const auto plan = plan_lines(describe({ 7, 1 }));

	const auto &values = plan.get_input_core(0);
	REQUIRE( values.get_rank() == 1 );
	CHECK( values.get_extent(0) == 7 );
	CHECK( values.get_stride(0) == 1 );

	for (const auto &offsets : list_offsets(plan.get_layout()))
	{
		CHECK( offsets[1] == 0 );
	}
}

TEST_CASE(
	"lookup_layout_plan should keep the offset and the strides of an input "
	"with a core of its own",
	"[lookup_layout_plan]"
)
{
	// The values are a view: the rows backwards and every other line.
	const std::vector<std::size_t> extents = { 5, 7, 2 };
	const std::vector<std::ptrdiff_t> strides = { -56, 4, 1 };
	const operand_descriptor values(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(strides),
			224
		),
		numerical_type::float32,
		nullptr
	);

	const auto plan = plan_lines(values);

	CHECK( plan.get_input_core(0).get_stride(0) == 4 );
	for (const auto &offsets : list_offsets(plan.get_layout()))
	{
		const auto i = offsets[0] / 6;
		const auto k = offsets[0] % 2;
		CHECK( offsets[1] == 224 - 56 * i + k );
	}
}

TEST_CASE(
	"lookup_layout_plan should take a core of its own from the trailing "
	"axes of an input when the rule places the cores last",
	"[lookup_layout_plan]"
)
{
	// Four images of 3 x 5 elements, and two coefficients for each.
	const std::array<operand_descriptor, 1> outputs = {{
		describe({ 4, 3, 5 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		describe({ 4, 3, 5 }),
		describe({ 4, 2 })
	}};
	const auto &rule = shape_rule_descriptor_of<scaled_image_rule>::get();
	const std::array<std::size_t, 1> walked = {{ 0 }};

	const lookup_layout_plan plan(
		make_trailing_core_frame({ 4, 3, 5 }, 2),
		make_span(outputs),
		make_span(inputs),
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(walked)
	);

	CHECK( plan.get_input_core(0).get_rank() == 0 );
	const auto &coefficients = plan.get_input_core(1);
	REQUIRE( coefficients.get_rank() == 1 );
	CHECK( coefficients.get_extent(0) == 2 );
	CHECK( coefficients.get_stride(0) == 1 );

	const auto elements = list_offsets(plan.get_layout());
	REQUIRE( elements.size() == 60 );
	for (const auto &offsets : elements)
	{
		CHECK( offsets[1] == offsets[0] );
		CHECK( offsets[2] == 2 * (offsets[0] / 15) );
	}
}

TEST_CASE(
	"lookup_layout_plan should hand its layout over",
	"[lookup_layout_plan]"
)
{
	auto plan = plan_lines(describe({ 5, 7, 2 }));

	const auto layout = plan.release_layout();

	CHECK( layout.get_number_of_operands() == 3 );
	CHECK( layout.compute_element_count() == 30 );
}

TEST_CASE(
	"lookup_layout_plan should reject a missing output and cores that do "
	"not match the inputs",
	"[lookup_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		describe({ 5, 3, 2 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		describe({ 5, 7, 2 }),
		describe({ 5, 3, 2 }, numerical_type::int64)
	}};
	const auto &rule =
		shape_rule_descriptor_of<ops::indexed_axis_shape_rule>::get();
	const auto cores = rule.get_input_cores();
	const std::array<std::size_t, 1> walked = {{ 1 }};
	const std::vector<std::size_t> axes = { 1 };
	const core_frame frame({ 5, 3, 2 }, make_span(axes));

	CHECK_THROWS_AS(
		lookup_layout_plan(
			frame,
			span<const operand_descriptor>(),
			make_span(inputs),
			cores,
			rule.get_placement(),
			make_span(walked)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		lookup_layout_plan(
			frame,
			make_span(outputs),
			make_span(inputs),
			make_span(cores.data(), 1),
			rule.get_placement(),
			make_span(walked)
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"lookup_layout_plan should reject an input that does not broadcast to "
	"the frame or does not have the axes of its core",
	"[lookup_layout_plan]"
)
{
	// Four lines of values against five batch elements.
	CHECK_THROWS_AS(
		plan_lines(describe({ 4, 7, 2 })),
		std::invalid_argument
	);
	// One axis does not reach the middle axis of the frame.
	CHECK_THROWS_AS( plan_lines(describe({ 2 })), std::invalid_argument );
}
