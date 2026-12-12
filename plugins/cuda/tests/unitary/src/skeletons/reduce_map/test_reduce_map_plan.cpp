// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/reduce_map/reduce_map_plan.hpp>

#include <loops/reduction_pass.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduce_map_layout_plan.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;

namespace
{

/// The size in bytes of the statistics of the plans.
constexpr std::size_t statistics_size = 8;

/// The position, in the map layout, of the statistics.
constexpr std::size_t map_statistics = 2;

/// The plan of a reduce-map of one contiguous float input into one float
/// output.
cuda::reduce_map_plan make_plan(
	std::vector<std::size_t> extents,
	std::vector<std::size_t> axes
)
{
	const auto layout =
		strided_layout::make_contiguous_layout(make_span(extents));
	const std::array<operand_descriptor, 1> outputs = {{
		operand_descriptor(layout, numerical_type::float32)
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		operand_descriptor(layout, numerical_type::float32)
	}};
	const reduce_map_layout_plan layouts(
		make_span(outputs),
		make_span(inputs),
		make_span(axes)
	);
	const std::array<std::size_t, 1> sizes = {{ 4 }};
	return cuda::reduce_map_plan(
		layouts,
		make_span(sizes),
		make_span(sizes),
		statistics_size
	);
}

} // anonymous namespace

TEST_CASE(
	"a reduce_map_plan should reduce every block into its statistics",
	"[reduce_map_plan]"
)
{
	const auto plan = make_plan({ 5, 6 }, { 1 });

	CHECK( plan.get_block_count() == 5 );
	const auto &reduction = plan.get_reduction_plan();
	CHECK( reduction.get_kept_layout().get_element_count() == 5 );
	CHECK( reduction.get_reduced_layout().get_element_count() == 6 );
	// The statistics are the output of the reduction, one after another.
	CHECK(
		reduction.get_kept_layout().get_stride(1, 0) ==
		std::int64_t(statistics_size)
	);
	REQUIRE( reduction.get_passes().size() == 1 );
	CHECK( reduction.get_passes()[0].fold_count == 6 );
	CHECK( reduction.get_scratch_slot_count() == 0 );
}

TEST_CASE(
	"a reduce_map_plan should map every element with the statistics of its "
	"block",
	"[reduce_map_plan]"
)
{
	SECTION("Reduced along the inner axis")
	{
		const auto plan = make_plan({ 5, 6 }, { 1 });
		const auto &map = plan.get_map_layout();

		CHECK( map.get_element_count() == 30 );
		REQUIRE( map.get_rank() == 2 );
		CHECK( map.get_stride(0, 0) == 4 );
		CHECK( map.get_stride(map_statistics, 0) == 0 );
		CHECK(
			map.get_stride(map_statistics, 1) ==
			std::int64_t(statistics_size)
		);
	}

	SECTION("Reduced along the outer axis")
	{
		const auto plan = make_plan({ 5, 6 }, { 0 });
		const auto &map = plan.get_map_layout();

		CHECK( plan.get_block_count() == 6 );
		REQUIRE( map.get_rank() == 2 );
		CHECK(
			map.get_stride(map_statistics, 0) ==
			std::int64_t(statistics_size)
		);
		CHECK( map.get_stride(map_statistics, 1) == 0 );
	}
}

TEST_CASE(
	"a reduce_map_plan should plan a second pass for long blocks",
	"[reduce_map_plan]"
)
{
	const auto plan = make_plan({ 1U << 22, 4 }, { 0 });

	CHECK( plan.get_block_count() == 4 );
	CHECK( plan.get_reduction_plan().get_passes().size() == 2 );
	CHECK( plan.get_reduction_plan().get_scratch_slot_count() > 4 );
}

TEST_CASE(
	"a reduce_map_plan should have no blocks when a kept axis is empty",
	"[reduce_map_plan]"
)
{
	const auto plan = make_plan({ 0, 6 }, { 1 });

	CHECK( plan.get_block_count() == 0 );
	CHECK( plan.get_map_layout().get_launch_count() == 0 );
}
