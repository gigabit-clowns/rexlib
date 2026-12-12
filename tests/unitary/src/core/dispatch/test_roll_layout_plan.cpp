// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/roll_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/roll_axis_shift.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using shift_list_type = std::vector<roll_axis_shift>;

operand_descriptor describe(
	std::vector<std::size_t> extents,
	std::vector<std::ptrdiff_t> strides,
	std::ptrdiff_t offset
)
{
	return operand_descriptor(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(strides),
			offset
		),
		numerical_type::float32,
		nullptr
	);
}

operand_descriptor describe(std::vector<std::size_t> extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

roll_layout_plan plan(
	const operand_descriptor &output,
	const operand_descriptor &input,
	const shift_list_type &shifts
)
{
	return roll_layout_plan(output, input, make_span(shifts));
}

std::size_t count_elements(const joint_layout &block)
{
	return block.compute_element_count();
}

// Copy the input into the output through every block, each element by the
// offsets the block gives it.
std::vector<int> run_blocks(
	const roll_layout_plan &plan,
	const std::vector<int> &input,
	std::size_t output_size
)
{
	std::vector<int> output(output_size, -1);
	for (const auto &block : plan.get_blocks())
	{
		const auto extents = block.get_extents();
		const auto output_strides = block.get_strides(0);
		const auto input_strides = block.get_strides(1);
		const auto count = count_elements(block);
		for (std::size_t element = 0; element < count; ++element)
		{
			auto output_offset = block.get_offset(0);
			auto input_offset = block.get_offset(1);
			auto rest = element;
			for (std::size_t axis = 0; axis < extents.size(); ++axis)
			{
				const auto position =
					static_cast<std::ptrdiff_t>(rest % extents[axis]);
				output_offset += position * output_strides[axis];
				input_offset += position * input_strides[axis];
				rest /= extents[axis];
			}
			output[static_cast<std::size_t>(output_offset)] =
				input[static_cast<std::size_t>(input_offset)];
		}
	}
	return output;
}

} // anonymous namespace

TEST_CASE(
	"roll_axis_shift should store the axis and shift it is given",
	"[roll_layout_plan]"
)
{
	const roll_axis_shift shift(2, 5);

	CHECK( shift.get_axis() == 2 );
	CHECK( shift.get_shift() == 5 );
}

TEST_CASE(
	"roll_layout_plan should make one block when nothing is shifted",
	"[roll_layout_plan]"
)
{
	const auto plan_of = plan(
		describe({ 4 }, { 1 }, 10),
		describe({ 4 }, { 1 }, 20),
		shift_list_type()
	);
	const auto blocks = plan_of.get_blocks();

	REQUIRE( blocks.size() == 1 );
	CHECK( blocks[0].get_extents()[0] == 4 );
	CHECK( blocks[0].get_offset(0) == 10 );
	CHECK( blocks[0].get_offset(1) == 20 );
}

TEST_CASE(
	"roll_layout_plan should split a shifted axis into two blocks",
	"[roll_layout_plan]"
)
{
	// A shift of 2 along an axis of extent 5: the output's first two
	// elements come from the input's last two, and its last three from the
	// input's first three.
	const auto plan_of = plan(
		describe({ 5 }),
		describe({ 5 }),
		{ roll_axis_shift(0, 2) }
	);
	const auto blocks = plan_of.get_blocks();

	REQUIRE( blocks.size() == 2 );

	CHECK( blocks[0].get_extents()[0] == 3 );
	CHECK( blocks[0].get_offset(0) == 2 );
	CHECK( blocks[0].get_offset(1) == 0 );

	CHECK( blocks[1].get_extents()[0] == 2 );
	CHECK( blocks[1].get_offset(0) == 0 );
	CHECK( blocks[1].get_offset(1) == 3 );
}

TEST_CASE(
	"roll_layout_plan should move every element forward by the shift",
	"[roll_layout_plan]"
)
{
	const std::vector<int> input = { 0, 1, 2, 3, 4, 5, 6 };
	for (std::size_t shift = 0; shift < 16; ++shift)
	{
		const auto output = run_blocks(
			plan(
				describe({ 7 }),
				describe({ 7 }),
				{ roll_axis_shift(0, shift) }
			),
			input,
			7
		);
		for (std::size_t i = 0; i < 7; ++i)
		{
			CHECK( output[(i + shift) % 7] == input[i] );
		}
	}
}

TEST_CASE(
	"roll_layout_plan should add the strides and the offsets of each operand "
	"into the offsets of a block",
	"[roll_layout_plan]"
)
{
	const auto plan_of = plan(
		describe({ 6 }, { 3 }, 100),
		describe({ 6 }, { 2 }, 50),
		{ roll_axis_shift(0, 4) }
	);
	const auto blocks = plan_of.get_blocks();

	REQUIRE( blocks.size() == 2 );

	CHECK( blocks[0].get_extents()[0] == 2 );
	CHECK( blocks[0].get_offset(0) == 100 + 4 * 3 );
	CHECK( blocks[0].get_offset(1) == 50 );

	CHECK( blocks[1].get_extents()[0] == 4 );
	CHECK( blocks[1].get_offset(0) == 100 );
	CHECK( blocks[1].get_offset(1) == 50 + 2 * 2 );
}

TEST_CASE(
	"roll_layout_plan should combine two shifted axes into four blocks that "
	"cover the output once",
	"[roll_layout_plan]"
)
{
	const auto plan_of = plan(
		describe({ 2, 3 }),
		describe({ 2, 3 }),
		{ roll_axis_shift(0, 1), roll_axis_shift(1, 1) }
	);

	REQUIRE( plan_of.get_blocks().size() == 4 );
	std::size_t total = 0;
	for (const auto &block : plan_of.get_blocks())
	{
		total += count_elements(block);
	}
	CHECK( total == 6 );

	const auto output = run_blocks(plan_of, { 0, 1, 2, 3, 4, 5 }, 6);
	CHECK( output == std::vector<int>({ 5, 3, 4, 2, 0, 1 }) );
}

TEST_CASE(
	"roll_layout_plan should leave out a shift by a whole extent and an axis "
	"without elements",
	"[roll_layout_plan]"
)
{
	SECTION( "a whole number of extents" )
	{
		const auto plan_of = plan(
			describe({ 3, 4 }),
			describe({ 3, 4 }),
			{ roll_axis_shift(0, 6), roll_axis_shift(1, 1) }
		);
		const auto blocks = plan_of.get_blocks();
		CHECK( blocks.size() == 2 );
	}

	SECTION( "an axis of one element" )
	{
		const auto plan_of = plan(
			describe({ 1, 4 }),
			describe({ 1, 4 }),
			{ roll_axis_shift(0, 1) }
		);
		const auto blocks = plan_of.get_blocks();
		CHECK( blocks.size() == 1 );
	}

	SECTION( "an axis without elements" )
	{
		const auto plan_of = plan(
			describe({ 0, 4 }),
			describe({ 0, 4 }),
			{ roll_axis_shift(0, 1), roll_axis_shift(1, 1) }
		);
		const auto blocks = plan_of.get_blocks();
		REQUIRE( blocks.size() == 2 );
		CHECK( count_elements(blocks[0]) == 0 );
		CHECK( count_elements(blocks[1]) == 0 );
	}
}

TEST_CASE(
	"roll_layout_plan should hand its blocks over",
	"[roll_layout_plan]"
)
{
	auto plan_of = plan(
		describe({ 4 }),
		describe({ 4 }),
		{ roll_axis_shift(0, 1) }
	);
	const auto blocks = plan_of.release_blocks();
	CHECK( blocks.size() == 2 );
}

TEST_CASE(
	"roll_layout_plan should refuse shifts it cannot plan",
	"[roll_layout_plan]"
)
{
	CHECK_THROWS_AS(
		plan(describe({ 4 }), describe({ 4 }), { roll_axis_shift(1, 1) }),
		std::out_of_range
	);
	CHECK_THROWS_AS(
		plan(
			describe({ 4, 2 }),
			describe({ 4, 2 }),
			{ roll_axis_shift(0, 1), roll_axis_shift(0, 2) }
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		plan(describe({ 4 }), describe({ 5 }), { roll_axis_shift(0, 1) }),
		std::invalid_argument
	);
}
