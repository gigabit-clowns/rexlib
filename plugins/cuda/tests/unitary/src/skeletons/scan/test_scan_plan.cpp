// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/scan/scan_plan.hpp>

#include <config.hpp>
#include <hardware/device_profile.hpp>
#include <loops/reduction_pass.hpp>
#include <loops/scan_pass.hpp>
#include <skeletons/reduction/reduction_plan.hpp>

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

strided_layout make_contiguous(std::vector<std::size_t> extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

/// The plan of a scan of one float input into one float output along an
/// axis, line by line unless a smaller minimum slab is given.
cuda::scan_plan make_plan(
	const strided_layout &output,
	const strided_layout &input,
	std::size_t axis,
	std::size_t minimum_slab_count = std::numeric_limits<std::size_t>::max()
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		operand_descriptor(output, numerical_type::float32)
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		operand_descriptor(input, numerical_type::float32)
	}};
	const scan_layout_plan layouts(
		make_span(outputs),
		make_span(inputs),
		axis,
		minimum_slab_count
	);
	return cuda::scan_plan(layouts, 4, 4);
}

cuda::scan_plan make_plan(const strided_layout &layout, std::size_t axis)
{
	return make_plan(layout, layout, axis);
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

} // anonymous namespace

TEST_CASE(
	"a scan_plan should scan lines that need no split in one pass",
	"[scan_plan]"
)
{
	const auto plan = make_plan(make_contiguous({ 1000, 64 }), 1);

	const auto scans = plan.get_scans();
	REQUIRE( scans.size() == 1 );
	CHECK( scans[0].rows == 32 );
	CHECK( scans[0].line_count == 1000 );
	CHECK( scans[0].length == 64 );
	CHECK( scans[0].chunk_size == 64 );
	CHECK( scans[0].chunk_count == 1 );
	CHECK( scans[0].source == cuda::reduction_source::operands );
	CHECK_FALSE( scans[0].seeded );
	CHECK_FALSE( plan.has_chunk_reduction() );
	CHECK( plan.get_scratch_slot_count() == 0 );
	CHECK( plan.get_axis_strides()[0] == 4 );
	CHECK( plan.get_axis_strides()[1] == 4 );
	CHECK( plan.get_lines_layout().get_kernel_element_count() == 1000 );
}

TEST_CASE(
	"a scan_plan should give each line a thread of its own where the lines "
	"are closer in memory than the elements of one",
	"[scan_plan]"
)
{
	const auto plan = make_plan(make_contiguous({ 1000, 64 }), 0);

	const auto scans = plan.get_scans();
	REQUIRE( scans.size() == 1 );
	CHECK( scans[0].rows == 1 );
	CHECK( scans[0].line_count == 64 );
	CHECK( scans[0].length == 1000 );
	CHECK( plan.get_axis_strides()[1] == 64 * 4 );
}

TEST_CASE(
	"a scan_plan should reduce the chunks of a long line, scan their "
	"accumulators and then scan each chunk from them",
	"[scan_plan]"
)
{
	const std::uint64_t length = std::uint64_t(1) << 20;
	const auto plan = make_plan(make_contiguous({ length }), 0);

	REQUIRE( plan.has_chunk_reduction() );
	const auto &reduction = plan.get_chunk_reduction();
	CHECK( reduction.rows == REXLIB_CUDA_BLOCK_SIZE );
	CHECK( reduction.kept_count == 1 );
	CHECK( reduction.reduced_count == length );
	CHECK( reduction.chunk_count > 1 );
	CHECK( reduction.sink == cuda::reduction_sink::scratch );
	CHECK_FALSE( reduction.accumulate );
	CHECK( plan.get_scratch_slot_count() == reduction.chunk_count );

	const auto scans = plan.get_scans();
	REQUIRE( scans.size() == 2 );
	CHECK( scans[0].source == cuda::reduction_source::scratch );
	CHECK( scans[0].length == reduction.chunk_count );
	CHECK( scans[0].chunk_count == 1 );
	CHECK_FALSE( scans[0].seeded );
	CHECK( scans[1].source == cuda::reduction_source::operands );
	CHECK( scans[1].rows == REXLIB_CUDA_BLOCK_SIZE );
	CHECK( scans[1].length == length );
	CHECK( scans[1].chunk_size == reduction.chunk_size );
	CHECK( scans[1].chunk_count == reduction.chunk_count );
	CHECK( scans[1].seeded );

	const auto axis = plan.make_axis_layout();
	CHECK( axis.get_rank() == 1 );
	CHECK( axis.get_extent(0) == length );
	CHECK( axis.get_stride(0, 0) == 4 );
}

TEST_CASE(
	"a scan_plan should scan the chunks of lines that are closer in memory "
	"than their elements a thread each, with the chunks of their reduction",
	"[scan_plan]"
)
{
	const auto plan = make_plan(make_contiguous({ 1 << 16, 64 }), 0);

	REQUIRE( plan.has_chunk_reduction() );
	const auto &reduction = plan.get_chunk_reduction();
	CHECK( reduction.order == cuda::reduction_order::lanes_first );
	CHECK( reduction.rows > 1 );

	const auto scans = plan.get_scans();
	REQUIRE( scans.size() == 2 );
	CHECK( scans[0].chunk_count == 1 );
	CHECK( scans[1].rows == 1 );
	CHECK( scans[1].chunk_size == reduction.chunk_size );
	CHECK( scans[1].chunk_count == reduction.chunk_count );
	CHECK( plan.get_scratch_slot_count() == 64 * reduction.chunk_count );
}

TEST_CASE(
	"a scan_plan should scan the chunk accumulators of every line in one "
	"chunk",
	"[scan_plan]"
)
{
	const std::uint64_t length = std::uint64_t(1) << 22;
	for (const std::size_t lines : { 1, 2, 63, 64, 200, 4096 })
	{
		for (const std::size_t axis : { 0, 1 })
		{
			const auto plan = axis == 0
				? make_plan(make_contiguous({ length, lines }), 0)
				: make_plan(make_contiguous({ lines, length }), 1);

			const auto scans = plan.get_scans();
			REQUIRE( !scans.empty() );
			CHECK( scans[0].chunk_count == 1 );
		}
	}
}

TEST_CASE(
	"a scan_plan should place the output and the input of each line in "
	"their own layouts",
	"[scan_plan]"
)
{
	const std::vector<std::size_t> extents = { 3, 5 };
	const std::vector<std::ptrdiff_t> transposed_strides = { 1, 3 };
	const auto output = strided_layout::make_custom_layout(
		make_span(extents),
		make_span(transposed_strides),
		0
	);
	const auto plan = make_plan(output, make_contiguous(extents), 1);

	CHECK( plan.get_axis_strides()[0] == 3 * 4 );
	CHECK( plan.get_axis_strides()[1] == 4 );
	const auto &lines = plan.get_lines_layout();
	REQUIRE( lines.get_kernel_rank() == 1 );
	CHECK( lines.get_stride(0, 0) == 4 );
	CHECK( lines.get_stride(1, 0) == 5 * 4 );
}

TEST_CASE(
	"a scan_plan should walk the lines the kernel cannot on the host",
	"[scan_plan]"
)
{
	const auto layout = make_alternating_layout(REXLIB_CUDA_MAX_KERNEL_RANK + 2);
	const auto plan = make_plan(layout, REXLIB_CUDA_MAX_KERNEL_RANK + 1);

	CHECK( plan.get_lines_layout().get_launch_count() == 2 );
	CHECK( plan.get_scans().size() == 1 );
}

TEST_CASE(
	"a scan_plan should scan nothing without lines or elements",
	"[scan_plan]"
)
{
	const auto no_lines = make_plan(make_contiguous({ 0, 5 }), 1);
	const auto no_elements = make_plan(make_contiguous({ 5, 0 }), 1);

	CHECK( no_lines.get_scans().empty() );
	CHECK_FALSE( no_lines.has_chunk_reduction() );
	CHECK( no_elements.get_scans().empty() );
	CHECK( no_elements.get_scratch_slot_count() == 0 );
}

TEST_CASE(
	"a scan_plan should scan a line of one element in one pass",
	"[scan_plan]"
)
{
	const auto plan = make_plan(make_contiguous({ 7, 1 }), 1);

	REQUIRE( plan.get_scans().size() == 1 );
	CHECK( plan.get_scans()[0].length == 1 );
	CHECK( plan.make_axis_layout().get_rank() == 0 );
}

TEST_CASE(
	"a scan_plan should reject slabs and operands of different extents "
	"along the axis",
	"[scan_plan]"
)
{
	CHECK_THROWS_AS(
		make_plan(make_contiguous({ 4, 8 }), make_contiguous({ 4, 8 }), 0, 1),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		make_plan(make_contiguous({ 4, 8 }), make_contiguous({ 4, 7 }), 1),
		std::invalid_argument
	);
}

TEST_CASE(
	"make_scan_grid_size should give a block to each work item up to the "
	"blocks that fill the device",
	"[scan_plan]"
)
{
	const cuda::device_profile profile(4, 65535);
	cuda::scan_pass pass{};
	pass.rows = 32;
	pass.line_count = 16;
	pass.length = 1000;
	pass.chunk_size = 1000;
	pass.chunk_count = 1;

	CHECK( cuda::make_scan_grid_size(pass, profile) == 2 );

	pass.line_count = 1 << 20;
	CHECK(
		cuda::make_scan_grid_size(pass, profile) ==
		4 * REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR
	);

	pass.line_count = 0;
	CHECK( cuda::make_scan_grid_size(pass, profile) == 0 );
}
