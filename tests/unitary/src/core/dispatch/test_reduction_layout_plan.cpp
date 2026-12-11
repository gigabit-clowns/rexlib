// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

operand_descriptor make_operand_descriptor(std::vector<std::size_t> extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

// The stride of an operand along the only axis of a layout.
std::ptrdiff_t get_stride(const joint_layout &layout, std::size_t operand)
{
	REQUIRE( layout.get_extents().size() == 1 );
	return layout.get_strides(operand)[0];
}

} // anonymous namespace

TEST_CASE(
	"reduction_layout_plan should split the axes into the kept ones and the "
	"reduced ones",
	"[reduction_layout_plan]"
)
{
	// Three rows of four elements, folded along each row.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 3 })
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 1> axes = {{ 1 }};

	const reduction_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false
	);

	CHECK( plan.get_reduction_count() == 4 );

	// The kept layout holds the input and then the output.
	const auto &kept = plan.get_kept_layout();
	CHECK( kept.compute_element_count() == 3 );
	REQUIRE( kept.get_number_of_operands() == 2 );
	CHECK( get_stride(kept, 0) == 4 );
	CHECK( get_stride(kept, 1) == 1 );

	// The reduced layout holds the input alone.
	const auto &reduced = plan.get_reduced_layout();
	CHECK( reduced.compute_element_count() == 4 );
	REQUIRE( reduced.get_number_of_operands() == 1 );
	CHECK( get_stride(reduced, 0) == 1 );
}

TEST_CASE(
	"reduction_layout_plan should plan the same iteration when the reduced "
	"axes are kept with one element",
	"[reduction_layout_plan]"
)
{
	// Three rows of four elements, folded along each column.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 1, 4 })
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 1> axes = {{ 0 }};

	const reduction_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		true
	);

	CHECK( plan.get_reduction_count() == 3 );

	const auto &kept = plan.get_kept_layout();
	CHECK( kept.compute_element_count() == 4 );
	CHECK( get_stride(kept, 0) == 1 );
	CHECK( get_stride(kept, 1) == 1 );

	const auto &reduced = plan.get_reduced_layout();
	CHECK( reduced.compute_element_count() == 3 );
	CHECK( get_stride(reduced, 0) == 4 );
}

TEST_CASE(
	"reduction_layout_plan should fold every element into one output when "
	"all axes are reduced",
	"[reduction_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({})
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 2> axes = {{ 0, 1 }};

	const reduction_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false
	);

	CHECK( plan.get_reduction_count() == 12 );
	CHECK( plan.get_kept_layout().compute_element_count() == 1 );
	CHECK( plan.get_reduced_layout().compute_element_count() == 12 );
}

TEST_CASE(
	"reduction_layout_plan should add its counters to the reduced layout",
	"[reduction_layout_plan]"
)
{
	// Two blocks of three rows of four elements, folded over each block.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 2 })
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 2, 3, 4 })
	}};
	const std::array<std::size_t, 2> axes = {{ 2, 1 }};
	const std::vector<std::vector<std::size_t>> linear = { { 1, 2 } };
	const std::vector<std::vector<std::size_t>> coordinates = {
		{ 1 },
		{ 2 }
	};

	const reduction_layout_plan linear_plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false,
		make_span(linear)
	);
	const reduction_layout_plan coordinate_plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false,
		make_span(coordinates)
	);

	// The linear counter runs with the input, which lets the two reduced
	// axes merge.
	const auto &reduced = linear_plan.get_reduced_layout();
	REQUIRE( reduced.get_number_of_operands() == 2 );
	CHECK( get_stride(reduced, 0) == 1 );
	CHECK( get_stride(reduced, 1) == 1 );
	CHECK( reduced.get_offset(1) == 0 );

	// One counter per reduced axis, each striding along its axis alone.
	const auto &coordinate_layout = coordinate_plan.get_reduced_layout();
	REQUIRE( coordinate_layout.get_number_of_operands() == 3 );
	REQUIRE( coordinate_layout.get_rank() == 2 );
	const auto input_strides = coordinate_layout.get_strides(0);
	const auto row_strides = coordinate_layout.get_strides(1);
	const auto column_strides = coordinate_layout.get_strides(2);
	for (std::size_t axis = 0; axis < 2; ++axis)
	{
		const auto is_column = input_strides[axis] == 1;
		CHECK( column_strides[axis] == (is_column ? 1 : 0) );
		CHECK( row_strides[axis] == (is_column ? 0 : 1) );
	}

	// Neither changes the kept layout.
	CHECK( linear_plan.get_kept_layout().get_number_of_operands() == 2 );
	CHECK( coordinate_plan.get_kept_layout().get_number_of_operands() == 2 );
}

TEST_CASE(
	"reduction_layout_plan should reject operands the reduction does not "
	"admit",
	"[reduction_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 3 })
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 1> axes = {{ 1 }};

	SECTION( "no input" )
	{
		CHECK_THROWS_AS(
			reduction_layout_plan(
				make_span(outputs),
				span<const operand_descriptor>(),
				make_span(axes),
				false
			),
			std::invalid_argument
		);
	}

	SECTION( "an axis beyond the rank" )
	{
		const std::array<std::size_t, 1> beyond = {{ 2 }};
		CHECK_THROWS_AS(
			reduction_layout_plan(
				make_span(outputs),
				make_span(inputs),
				make_span(beyond),
				false
			),
			std::out_of_range
		);
	}

	SECTION( "an output of another rank" )
	{
		CHECK_THROWS_AS(
			reduction_layout_plan(
				make_span(outputs),
				make_span(inputs),
				make_span(axes),
				true
			),
			std::invalid_argument
		);
	}

	SECTION( "a counter of a kept axis" )
	{
		const std::vector<std::vector<std::size_t>> counters = { { 0 } };
		CHECK_THROWS_AS(
			reduction_layout_plan(
				make_span(outputs),
				make_span(inputs),
				make_span(axes),
				false,
				make_span(counters)
			),
			std::invalid_argument
		);
	}
}
