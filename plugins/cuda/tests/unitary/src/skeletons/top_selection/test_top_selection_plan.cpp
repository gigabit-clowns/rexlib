// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/top_selection/top_selection_plan.hpp>

#include <config.hpp>
#include <hardware/device_profile.hpp>
#include <loops/reduction_pass.hpp>
#include <loops/top_selection_pass.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

/// The partition budget of the plans of these tests: one wave of 16
/// multiprocessors.
constexpr std::uint64_t partition_budget =
	16 * REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR;

strided_layout make_contiguous(std::vector<std::size_t> extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

/// The plan of a selection of k of the float elements of a contiguous
/// source along an axis, into contiguous outputs, line by line unless a
/// smaller minimum slab is given, with a budget of partitions.
cuda::top_selection_plan make_plan(
	std::vector<std::size_t> extents,
	std::size_t axis,
	std::size_t kept,
	std::size_t minimum_slab_count = std::numeric_limits<std::size_t>::max(),
	std::uint64_t budget = partition_budget
)
{
	const auto source = make_contiguous(extents);
	extents[axis] = kept;
	const auto selected = make_contiguous(extents);
	const std::array<operand_descriptor, 2> outputs = {{
		operand_descriptor(selected, numerical_type::float32),
		operand_descriptor(selected, numerical_type::int64)
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		operand_descriptor(source, numerical_type::float32)
	}};
	const scan_layout_plan layouts(
		make_span(outputs),
		make_span(inputs),
		axis,
		minimum_slab_count
	);
	return cuda::top_selection_plan(layouts, 4, budget);
}

/// A layout of axes of two elements whose strides alternate in sign, so
/// that no two of them merge.
strided_layout make_alternating_layout(std::size_t rank)
{
	const std::vector<std::size_t> extents(rank, 2);
	std::vector<std::ptrdiff_t> strides(rank);
	std::ptrdiff_t offset = 0;
	std::ptrdiff_t stride = 1;
	for (std::size_t axis = rank; axis-- > 0;)
	{
		const bool is_reversed = axis % 2 != 0;
		strides[axis] = is_reversed ? -stride : stride;
		offset += is_reversed ? stride : 0;
		stride *= 2;
	}

	return strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		offset
	);
}

/// Check that every pass but the last cuts its lines into partitions of at
/// least the minimum, writes runs the next one reads, and never reads the
/// scratch it writes.
void check_block_passes(
	const cuda::top_selection_plan &plan,
	std::uint64_t line_count
)
{
	const auto passes = plan.get_passes();
	REQUIRE_FALSE( passes.empty() );
	const std::uint64_t minimum = std::max<std::uint64_t>(
		REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION,
		std::uint64_t(REXLIB_CUDA_TOP_SELECTION_KEPT_RATIO) * plan.get_kept()
	);
	for (std::size_t index = 0; index < passes.size(); ++index)
	{
		INFO( "pass " << index );
		const auto &pass = passes[index];
		CHECK( pass.regime == cuda::top_selection_regime::block );
		CHECK( pass.line_count == line_count );
		CHECK( pass.kept == plan.get_kept() );
		CHECK( pass.length / pass.partition_count >= plan.get_kept() );
		if (pass.partition_count > 1)
		{
			CHECK( pass.length / pass.partition_count >= minimum );
		}

		const bool is_last = index + 1 == passes.size();
		CHECK( (pass.partition_count == 1) == is_last );
		CHECK(
			pass.sink == (is_last
				? cuda::reduction_sink::outputs
				: cuda::reduction_sink::scratch)
		);
		if (index == 0)
		{
			CHECK( pass.source == cuda::reduction_source::operands );
			CHECK( pass.length == plan.get_length() );
			continue;
		}

		const auto &previous = passes[index - 1];
		CHECK( pass.source == cuda::reduction_source::scratch );
		CHECK( pass.read_buffer == previous.write_buffer );
		CHECK( pass.length == previous.partition_count * plan.get_kept() );
		CHECK(
			plan.get_run_slot_count(pass.read_buffer) >=
				line_count * pass.length
		);
		if (!is_last)
		{
			CHECK( pass.write_buffer != pass.read_buffer );
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"a top_selection_plan should select short lines a warp a line",
	"[top_selection_plan]"
)
{
	const auto plan = make_plan({ 1000, 64 }, 1, 4);

	CHECK( plan.get_regime() == cuda::top_selection_regime::warp );
	const auto passes = plan.get_passes();
	REQUIRE( passes.size() == 1 );
	CHECK( passes[0].regime == cuda::top_selection_regime::warp );
	CHECK( passes[0].line_count == 1000 );
	CHECK( passes[0].length == 64 );
	CHECK( passes[0].kept == 4 );
	CHECK( passes[0].partition_count == 1 );
	CHECK( passes[0].source == cuda::reduction_source::operands );
	CHECK( passes[0].sink == cuda::reduction_sink::outputs );
	CHECK( plan.get_run_slot_count(0) == 0 );
	CHECK( plan.get_run_slot_count(1) == 0 );
	CHECK( plan.get_sort_entry_count() == 0 );
	CHECK( plan.get_axis_strides()[0] == 4 );
	CHECK( plan.get_axis_strides()[1] == 8 );
	CHECK( plan.get_axis_strides()[2] == 4 );
	CHECK( plan.get_lines_layout().get_kernel_element_count() == 1000 );
	CHECK( plan.get_value_size() == 4 );
}

TEST_CASE(
	"a top_selection_plan should select by threads up to its limit on the "
	"length and by blocks past it",
	"[top_selection_plan]"
)
{
	const std::size_t limit = REXLIB_CUDA_TOP_SELECTION_WARP_LENGTH;

	CHECK(
		make_plan({ 8, limit }, 1, limit).get_regime() ==
		cuda::top_selection_regime::warp
	);
	CHECK(
		make_plan({ 8, limit + 1 }, 1, 1).get_regime() ==
		cuda::top_selection_regime::block
	);
}

TEST_CASE(
	"a top_selection_plan should select by blocks up to its limit on the "
	"elements kept and sort past it",
	"[top_selection_plan]"
)
{
	const std::size_t limit = REXLIB_CUDA_TOP_SELECTION_MAX_KEPT;

	CHECK(
		make_plan({ 2, 4096 }, 1, limit).get_regime() ==
		cuda::top_selection_regime::block
	);
	CHECK(
		make_plan({ 2, 4096 }, 1, limit + 1).get_regime() ==
		cuda::top_selection_regime::sort
	);
}

TEST_CASE(
	"a top_selection_plan should select a line too short to cut in one pass "
	"of one block",
	"[top_selection_plan]"
)
{
	const auto plan = make_plan({ 1000, 1000 }, 1, 10);

	const auto passes = plan.get_passes();
	REQUIRE( passes.size() == 1 );
	CHECK( passes[0].partition_count == 1 );
	CHECK( passes[0].sink == cuda::reduction_sink::outputs );
	CHECK( plan.get_run_slot_count(0) == 0 );
	check_block_passes(plan, 1000);
}

TEST_CASE(
	"a top_selection_plan should cut a long line into partitions and merge "
	"their runs",
	"[top_selection_plan]"
)
{
	const std::size_t length = std::size_t(1) << 20;
	const auto plan = make_plan({ length }, 0, 64);

	const auto passes = plan.get_passes();
	REQUIRE( passes.size() == 2 );
	CHECK(
		passes[0].partition_count ==
		length / REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION
	);
	CHECK( passes[0].write_buffer == 0 );
	CHECK( plan.get_run_slot_count(0) == passes[0].partition_count * 64 );
	CHECK( plan.get_run_slot_count(1) == 0 );
	check_block_passes(plan, 1);
}

TEST_CASE(
	"a top_selection_plan should merge the runs of many partitions in "
	"several passes, alternating its scratch",
	"[top_selection_plan]"
)
{
	// Partitions enough that their runs need two merge passes.
	const auto plan = make_plan(
		{ std::size_t(1) << 24 },
		0,
		1024,
		std::numeric_limits<std::size_t>::max(),
		256
	);

	CHECK( plan.get_passes().size() > 2 );
	CHECK( plan.get_run_slot_count(0) > 0 );
	CHECK( plan.get_run_slot_count(1) > 0 );
	check_block_passes(plan, 1);
}

TEST_CASE(
	"a top_selection_plan should cut the lines into partitions of an exact "
	"minimum, and those of a length just under it not at all",
	"[top_selection_plan]"
)
{
	const std::size_t minimum = REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION;

	CHECK(
		make_plan({ 2 * minimum }, 0, 4).get_passes()[0].partition_count == 2
	);
	CHECK(
		make_plan({ 2 * minimum - 1 }, 0, 4).get_passes()[0]
			.partition_count == 1
	);
	CHECK(
		make_plan({ 3 * minimum + 5 }, 0, 4).get_passes()[0]
			.partition_count == 3
	);
}

TEST_CASE(
	"a top_selection_plan should give partitions of at least the elements "
	"kept times its ratio",
	"[top_selection_plan]"
)
{
	const std::size_t kept = REXLIB_CUDA_TOP_SELECTION_MAX_KEPT;
	const auto plan = make_plan({ std::size_t(1) << 22 }, 0, kept);

	check_block_passes(plan, 1);
}

TEST_CASE(
	"a top_selection_plan should not cut lines into more partitions than "
	"its budget gives them",
	"[top_selection_plan]"
)
{
	const std::uint64_t budget = partition_budget;
	// Long enough that each of 4 lines would take twice its share.
	const std::size_t length =
		2 * (budget / 4) * REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION;

	const auto few = make_plan({ 4, length }, 1, 64);
	CHECK( few.get_passes()[0].partition_count == budget / 4 );
	check_block_passes(few, 4);

	const auto many = make_plan({ 2 * budget, 100000 }, 1, 64);
	REQUIRE( many.get_passes().size() == 1 );
	CHECK( many.get_passes()[0].partition_count == 1 );
}

TEST_CASE(
	"a top_selection_plan should sort the lines whole when more elements "
	"are kept than a block holds",
	"[top_selection_plan]"
)
{
	const auto plan = make_plan({ 2, 4096 }, 1, 2000);

	CHECK( plan.get_regime() == cuda::top_selection_regime::sort );
	CHECK( plan.get_passes().empty() );
	CHECK( plan.get_sort_group_line_count() == 2 );
	CHECK( plan.get_sort_entry_count() == 2 * 4096 );
	CHECK( plan.get_run_slot_count(0) == 0 );
	CHECK( plan.get_length() == 4096 );
	CHECK( plan.get_kept() == 2000 );
}

TEST_CASE(
	"a top_selection_plan should sort large lines in groups within its "
	"budget, and a line past it whole",
	"[top_selection_plan]"
)
{
	const std::size_t length = std::size_t(1) << 22;
	const auto plan = make_plan({ 3, length }, 1, 2000);

	CHECK( plan.get_sort_group_line_count() == 1 );
	CHECK( plan.get_sort_entry_count() == length );
}

TEST_CASE(
	"a top_selection_plan should keep every element of a line",
	"[top_selection_plan]"
)
{
	const auto plan = make_plan({ 3, 5000 }, 1, 5000);

	CHECK( plan.get_regime() == cuda::top_selection_regime::sort );
	CHECK( plan.get_kept() == plan.get_length() );
}

TEST_CASE(
	"a top_selection_plan should plan nothing when nothing is kept or there "
	"are no lines",
	"[top_selection_plan]"
)
{
	const auto none_kept = make_plan({ 4, 3000 }, 1, 0);
	CHECK( none_kept.get_passes().empty() );
	CHECK( none_kept.get_sort_entry_count() == 0 );

	const auto no_lines = make_plan({ 0, 3000 }, 1, 4);
	CHECK( no_lines.get_passes().empty() );

	const auto no_lines_sorted = make_plan({ 0, 3000 }, 1, 2000);
	CHECK( no_lines_sorted.get_sort_entry_count() == 0 );
}

TEST_CASE(
	"a top_selection_plan should leave to the host the axes past those a "
	"kernel walks",
	"[top_selection_plan]"
)
{
	const std::size_t rank = REXLIB_CUDA_MAX_KERNEL_RANK + 2;
	const auto source = make_alternating_layout(rank);
	const std::array<operand_descriptor, 2> outputs = {{
		operand_descriptor(source, numerical_type::float32),
		operand_descriptor(source, numerical_type::int64)
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		operand_descriptor(source, numerical_type::float32)
	}};
	const scan_layout_plan layouts(
		make_span(outputs),
		make_span(inputs),
		rank - 1,
		std::numeric_limits<std::size_t>::max()
	);
	const cuda::top_selection_plan plan(layouts, 4, partition_budget);

	CHECK( plan.get_lines_layout().get_launch_count() == 2 );
	REQUIRE( plan.get_passes().size() == 1 );
	CHECK(
		plan.get_passes()[0].line_count ==
		plan.get_lines_layout().get_kernel_element_count()
	);
}

TEST_CASE(
	"a top_selection_plan should reject an iteration not planned line by "
	"line",
	"[top_selection_plan]"
)
{
	CHECK_THROWS_AS(
		make_plan({ 64, 64 }, 0, 4, 1),
		std::invalid_argument
	);
}

TEST_CASE(
	"make_top_selection_grid_size should give a block per group of work "
	"items within what fills the device",
	"[top_selection_plan]"
)
{
	const cuda::device_profile profile(4, 65535);
	const unsigned filled = 4 * REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR;

	CHECK( cuda::make_top_selection_grid_size(0, 1, profile) == 0 );
	CHECK( cuda::make_top_selection_grid_size(3, 1, profile) == 3 );
	CHECK(
		cuda::make_top_selection_grid_size(
			REXLIB_CUDA_BLOCK_SIZE + 1,
			REXLIB_CUDA_BLOCK_SIZE,
			profile
		) == 2
	);
	CHECK(
		cuda::make_top_selection_grid_size(1000000, 1, profile) == filled
	);
}

TEST_CASE(
	"make_top_selection_partition_budget should give one wave of the block "
	"kernel on the device",
	"[top_selection_plan]"
)
{
	const cuda::device_profile profile(16, 65535);

	CHECK(
		cuda::make_top_selection_partition_budget(profile) ==
			16 * REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR
	);
}
