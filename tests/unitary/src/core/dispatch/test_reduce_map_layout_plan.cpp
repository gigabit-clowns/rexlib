// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/reduce_map_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>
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

reduce_map_layout_plan make_plan(
	std::vector<std::size_t> output_extents,
	std::vector<std::size_t> input_extents,
	const std::vector<std::size_t> &axes
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor(std::move(output_extents))
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor(std::move(input_extents))
	}};
	return reduce_map_layout_plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes)
	);
}

// The strides of an operand, from the innermost axis of the layout to the
// outermost one.
std::vector<std::ptrdiff_t> get_strides(
	const joint_layout &layout,
	std::size_t operand
)
{
	const auto strides = layout.get_strides(operand);
	return std::vector<std::ptrdiff_t>(strides.begin(), strides.end());
}

// The position, in a map layout, of the output, the input and the
// statistics.
const std::size_t map_output = 0;
const std::size_t map_input = 1;
const std::size_t map_statistics = 2;

} // anonymous namespace

TEST_CASE(
	"reduce_map_layout_plan should give a block per position along the axes "
	"that are not reduced",
	"[reduce_map_layout_plan]"
)
{
	// Three rows of four elements, with each row a block.
	const auto plan = make_plan({ 3, 4 }, { 3, 4 }, { 1 });

	CHECK( plan.get_block_count() == 3 );
	CHECK( plan.get_reduction_layouts().get_reduction_count() == 4 );

	// The kept layout holds the input and then the statistics.
	const auto &kept = plan.get_reduction_layouts().get_kept_layout();
	REQUIRE( kept.get_number_of_operands() == 2 );
	CHECK( kept.compute_element_count() == 3 );
	CHECK( get_strides(kept, 0) == std::vector<std::ptrdiff_t>{ 4 } );
	CHECK( get_strides(kept, 1) == std::vector<std::ptrdiff_t>{ 1 } );

	// The reduced layout holds the input alone.
	const auto &reduced = plan.get_reduction_layouts().get_reduced_layout();
	REQUIRE( reduced.get_number_of_operands() == 1 );
	CHECK( reduced.compute_element_count() == 4 );
	CHECK( get_strides(reduced, 0) == std::vector<std::ptrdiff_t>{ 1 } );

	// The statistics of the map stay where they are along a row.
	const auto &map = plan.get_map_layout();
	REQUIRE( map.get_number_of_operands() == 3 );
	CHECK( map.compute_element_count() == 12 );
	CHECK(
		get_strides(map, map_output) == std::vector<std::ptrdiff_t>{ 1, 4 }
	);
	CHECK(
		get_strides(map, map_input) == std::vector<std::ptrdiff_t>{ 1, 4 }
	);
	CHECK(
		get_strides(map, map_statistics) ==
		std::vector<std::ptrdiff_t>{ 0, 1 }
	);
}

TEST_CASE(
	"reduce_map_layout_plan should reduce along an axis that is not the "
	"last",
	"[reduce_map_layout_plan]"
)
{
	// Three rows of four elements, with each column a block.
	const auto plan = make_plan({ 3, 4 }, { 3, 4 }, { 0 });

	CHECK( plan.get_block_count() == 4 );
	CHECK( plan.get_reduction_layouts().get_reduction_count() == 3 );
	CHECK(
		get_strides(plan.get_reduction_layouts().get_kept_layout(), 0) ==
		std::vector<std::ptrdiff_t>{ 1 }
	);
	CHECK(
		get_strides(plan.get_reduction_layouts().get_kept_layout(), 1) ==
		std::vector<std::ptrdiff_t>{ 1 }
	);
	CHECK(
		get_strides(plan.get_reduction_layouts().get_reduced_layout(), 0) ==
		std::vector<std::ptrdiff_t>{ 4 }
	);
	CHECK(
		get_strides(plan.get_map_layout(), map_statistics) ==
		std::vector<std::ptrdiff_t>{ 1, 0 }
	);
}

TEST_CASE(
	"reduce_map_layout_plan should lay the statistics out in row major "
	"order of the axes that are not reduced",
	"[reduce_map_layout_plan]"
)
{
	const auto plan = make_plan({ 2, 3, 5 }, { 2, 3, 5 }, { 1 });

	CHECK( plan.get_block_count() == 10 );
	CHECK( plan.get_reduction_layouts().get_reduction_count() == 3 );
	CHECK(
		get_strides(plan.get_map_layout(), map_statistics) ==
		std::vector<std::ptrdiff_t>{ 1, 0, 5 }
	);
}

TEST_CASE(
	"reduce_map_layout_plan should give one block when every axis is "
	"reduced",
	"[reduce_map_layout_plan]"
)
{
	const auto plan = make_plan({ 3, 4 }, { 3, 4 }, { 0, 1 });

	CHECK( plan.get_block_count() == 1 );
	CHECK( plan.get_reduction_layouts().get_reduction_count() == 12 );
	CHECK(
		plan.get_reduction_layouts().get_kept_layout()
			.compute_element_count() == 1
	);

	const auto &map = plan.get_map_layout();
	CHECK( map.compute_element_count() == 12 );
	for (const auto stride : get_strides(map, map_statistics))
	{
		CHECK( stride == 0 );
	}
}

TEST_CASE(
	"reduce_map_layout_plan should give a block per element when no axis "
	"is reduced",
	"[reduce_map_layout_plan]"
)
{
	const auto plan = make_plan({ 3, 4 }, { 3, 4 }, {});

	CHECK( plan.get_block_count() == 12 );
	CHECK( plan.get_reduction_layouts().get_reduction_count() == 1 );
	CHECK(
		plan.get_reduction_layouts().get_kept_layout()
			.compute_element_count() == 12
	);
	CHECK( plan.get_map_layout().compute_element_count() == 12 );
}

TEST_CASE(
	"reduce_map_layout_plan should plan empty operands",
	"[reduce_map_layout_plan]"
)
{
	SECTION( "without blocks" )
	{
		const auto plan = make_plan({ 0, 4 }, { 0, 4 }, { 1 });

		CHECK( plan.get_block_count() == 0 );
		CHECK( plan.get_reduction_layouts().get_reduction_count() == 4 );
		CHECK( plan.get_map_layout().compute_element_count() == 0 );
	}

	SECTION( "with blocks of no elements" )
	{
		const auto plan = make_plan({ 3, 0 }, { 3, 0 }, { 1 });

		CHECK( plan.get_block_count() == 3 );
		CHECK( plan.get_reduction_layouts().get_reduction_count() == 0 );
		CHECK( plan.get_map_layout().compute_element_count() == 0 );
	}
}

TEST_CASE(
	"reduce_map_layout_plan should broadcast an input to the first output",
	"[reduce_map_layout_plan]"
)
{
	// One row of four elements, repeated three times.
	const auto plan = make_plan({ 3, 4 }, { 1, 4 }, { 1 });

	CHECK( plan.get_block_count() == 3 );
	CHECK(
		get_strides(plan.get_reduction_layouts().get_kept_layout(), 0) ==
		std::vector<std::ptrdiff_t>{ 0 }
	);
	CHECK(
		get_strides(plan.get_map_layout(), map_input) ==
		std::vector<std::ptrdiff_t>{ 1, 0 }
	);
}

TEST_CASE(
	"reduce_map_layout_plan should reject a call without operands",
	"[reduce_map_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> operands = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const span<const operand_descriptor> none;
	const std::array<std::size_t, 1> axes = {{ 1 }};

	CHECK_THROWS_AS(
		reduce_map_layout_plan(none, make_span(operands), make_span(axes)),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		reduce_map_layout_plan(make_span(operands), none, make_span(axes)),
		std::invalid_argument
	);
}

TEST_CASE(
	"reduce_map_layout_plan should reject an axis beyond the rank",
	"[reduce_map_layout_plan]"
)
{
	CHECK_THROWS_AS(
		make_plan({ 3, 4 }, { 3, 4 }, { 2 }),
		std::out_of_range
	);
}

TEST_CASE(
	"reduce_map_layout_plan should reject an input that does not broadcast "
	"to the first output",
	"[reduce_map_layout_plan]"
)
{
	CHECK_THROWS_AS(
		make_plan({ 3, 4 }, { 2, 4 }, { 1 }),
		std::invalid_argument
	);
}
