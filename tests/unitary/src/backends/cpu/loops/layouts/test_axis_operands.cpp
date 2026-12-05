// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/layouts/axis_operands.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// An operand of extents (2, 3, 4) whose axes cannot be merged.
strided_layout make_operand_layout()
{
	const std::vector<std::size_t> extents = { 2, 3, 4 };
	const std::vector<std::ptrdiff_t> strides = { 100, 10, 1 };
	return strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		7
	);
}

// The strides of an operand, from the innermost axis of the layout to the
// outermost one.
std::vector<std::ptrdiff_t> strides_of(
	const joint_layout &layout,
	std::size_t operand
)
{
	const auto strides = layout.get_strides(operand);
	return std::vector<std::ptrdiff_t>(strides.begin(), strides.end());
}

std::vector<std::size_t> extents_of(const joint_layout &layout)
{
	const auto extents = layout.get_extents();
	return std::vector<std::size_t>(extents.begin(), extents.end());
}

} // anonymous namespace

TEST_CASE(
	"add_operand_along adds an operand along the axes at its offset",
	"[axis_operands]"
)
{
	const auto operand_layout = make_operand_layout();
	const std::vector<std::size_t> axes = { 0, 2 };
	joint_layout_builder builder;

	add_operand_along(builder, operand_layout, make_span(axes));
	const auto layout = builder.build();

	CHECK( extents_of(layout) == std::vector<std::size_t>{ 4, 2 } );
	CHECK( strides_of(layout, 0) == std::vector<std::ptrdiff_t>{ 1, 100 } );
	CHECK( layout.get_offset(0) == 7 );
}

TEST_CASE(
	"add_displacement_along adds an operand along the axes at zero",
	"[axis_operands]"
)
{
	const auto operand_layout = make_operand_layout();
	const std::vector<std::size_t> axes = { 1, 2 };
	joint_layout_builder builder;

	add_displacement_along(builder, operand_layout, make_span(axes));
	const auto layout = builder.build();

	CHECK( extents_of(layout) == std::vector<std::size_t>{ 4, 3 } );
	CHECK( strides_of(layout, 0) == std::vector<std::ptrdiff_t>{ 1, 10 } );
	CHECK( layout.get_offset(0) == 0 );
}

TEST_CASE(
	"add_operand_along and add_displacement_along share a layout",
	"[axis_operands]"
)
{
	const auto operand_layout = make_operand_layout();
	const std::vector<std::size_t> axes = { 1 };
	joint_layout_builder builder;

	add_operand_along(builder, operand_layout, make_span(axes));
	add_displacement_along(builder, operand_layout, make_span(axes));
	const auto layout = builder.build();

	CHECK( extents_of(layout) == std::vector<std::size_t>{ 3 } );
	CHECK( strides_of(layout, 0) == std::vector<std::ptrdiff_t>{ 10 } );
	CHECK( strides_of(layout, 1) == std::vector<std::ptrdiff_t>{ 10 } );
	CHECK( layout.get_offset(0) == 7 );
	CHECK( layout.get_offset(1) == 0 );
}

TEST_CASE(
	"add_operand_along over no axis adds one element",
	"[axis_operands]"
)
{
	const auto operand_layout = make_operand_layout();
	joint_layout_builder builder;

	add_operand_along(builder, operand_layout, span<const std::size_t>());
	const auto layout = builder.build();

	CHECK( layout.compute_element_count() == 1 );
	CHECK( layout.get_offset(0) == 7 );
}

TEST_CASE(
	"add_operand_along and add_displacement_along reject an axis beyond "
	"the rank",
	"[axis_operands]"
)
{
	const auto operand_layout = make_operand_layout();
	const std::vector<std::size_t> axes = { 0, 3 };
	joint_layout_builder builder;

	CHECK_THROWS_AS(
		add_operand_along(builder, operand_layout, make_span(axes)),
		std::out_of_range
	);
	CHECK_THROWS_AS(
		add_displacement_along(builder, operand_layout, make_span(axes)),
		std::out_of_range
	);
}
