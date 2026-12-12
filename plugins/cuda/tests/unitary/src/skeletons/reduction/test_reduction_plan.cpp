// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/reduction/reduction_plan.hpp>

#include <config.hpp>
#include <hardware/device_profile.hpp>
#include <loops/reduction_pass.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduction_counter.hpp>
#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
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

operand_descriptor make_descriptor(const strided_layout &layout)
{
	return operand_descriptor(layout, numerical_type::float32);
}

operand_descriptor make_descriptor(std::vector<std::size_t> extents)
{
	return make_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents))
	);
}

/// The plan of a reduction of one float input into one float output, with
/// the counter of the linear index within the reduced space if asked.
cuda::reduction_plan make_plan(
	const operand_descriptor &output,
	const operand_descriptor &input,
	std::vector<std::size_t> axes,
	bool is_indexed = false
)
{
	const std::array<operand_descriptor, 1> outputs = {{ output }};
	const std::array<operand_descriptor, 1> inputs = {{ input }};
	std::vector<std::vector<std::size_t>> counters;
	if (is_indexed)
	{
		counters.push_back(make_reduction_counter(make_span(axes)));
	}
	const reduction_layout_plan layouts(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false,
		make_span(counters)
	);
	const std::array<std::size_t, 1> input_sizes = { 4 };
	return cuda::reduction_plan(
		layouts,
		make_span(input_sizes),
		4,
		counters.size()
	);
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
	"make_reduction_pass should fold short runs and runs of many kept "
	"elements by one thread each",
	"[reduction_plan]"
)
{
	const auto short_runs = cuda::make_reduction_pass(
		std::uint64_t(1) << 22,
		4,
		cuda::reduction_source::operands
	);
	const auto many_kept = cuda::make_reduction_pass(
		8192,
		1000,
		cuda::reduction_source::operands
	);

	CHECK( short_runs.rows == 1 );
	CHECK( short_runs.chunk_count == 1 );
	CHECK( short_runs.chunk_size == 4 );
	CHECK( many_kept.rows == 1 );
}

TEST_CASE(
	"make_reduction_pass should give a long run a warp when the kept "
	"elements are many, and a block when they are few",
	"[reduction_plan]"
)
{
	const auto warps = cuda::make_reduction_pass(
		1000,
		1000,
		cuda::reduction_source::operands
	);
	const auto blocks = cuda::make_reduction_pass(
		63,
		1000,
		cuda::reduction_source::scratch
	);

	CHECK( warps.rows == 32 );
	CHECK( warps.chunk_count == 1 );
	CHECK( blocks.rows == REXLIB_CUDA_BLOCK_SIZE );
	CHECK( blocks.source == cuda::reduction_source::scratch );
	CHECK( blocks.sink == cuda::reduction_sink::outputs );
	CHECK_FALSE( blocks.accumulate );
}

TEST_CASE(
	"make_reduction_pass should cut a long run into chunks of a fixed "
	"number of elements per thread",
	"[reduction_plan]"
)
{
	const std::uint64_t per_block =
		std::uint64_t(REXLIB_CUDA_BLOCK_SIZE) * REXLIB_CUDA_REDUCTION_CHUNK;
	const auto pass = cuda::make_reduction_pass(
		4,
		std::uint64_t(1) << 22,
		cuda::reduction_source::operands
	);

	CHECK( pass.rows == REXLIB_CUDA_BLOCK_SIZE );
	CHECK( pass.chunk_size == per_block );
	CHECK( pass.chunk_count == (std::uint64_t(1) << 22) / per_block );
	CHECK( pass.fold_count == std::uint64_t(1) << 22 );
}

TEST_CASE(
	"make_reduction_pass should lengthen the chunks of a run rather than "
	"take more threads than its bound",
	"[reduction_plan]"
)
{
	const std::uint64_t reduced_count = std::uint64_t(1) << 20;
	const auto pass = cuda::make_reduction_pass(
		8192,
		reduced_count,
		cuda::reduction_source::operands
	);

	CHECK( pass.rows == 1 );
	CHECK( pass.chunk_count == REXLIB_CUDA_REDUCTION_THREADS / 8192 );
	CHECK( pass.chunk_size * pass.chunk_count == reduced_count );
}

TEST_CASE(
	"make_reduction_pass should keep one chunk for a run of no elements",
	"[reduction_plan]"
)
{
	const auto pass = cuda::make_reduction_pass(
		5,
		0,
		cuda::reduction_source::operands
	);

	CHECK( pass.chunk_count == 1 );
	CHECK( pass.chunk_size == 1 );
	CHECK( pass.reduced_count == 0 );
}

TEST_CASE(
	"make_reduction_grid_size should give a block to each work item up to "
	"the blocks that fill the device",
	"[reduction_plan]"
)
{
	const cuda::device_profile profile(4, 65535);
	const auto few = cuda::make_reduction_pass(
		4,
		1000,
		cuda::reduction_source::operands
	);
	const auto many = cuda::make_reduction_pass(
		std::uint64_t(1) << 22,
		4,
		cuda::reduction_source::operands
	);
	const auto none = cuda::make_reduction_pass(
		0,
		4,
		cuda::reduction_source::operands
	);

	CHECK( cuda::make_reduction_grid_size(few, profile) == 4 );
	CHECK(
		cuda::make_reduction_grid_size(many, profile) ==
		4 * REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR
	);
	CHECK( cuda::make_reduction_grid_size(none, profile) == 0 );
}

TEST_CASE(
	"a reduction_plan should fold a run that needs no split in one pass",
	"[reduction_plan]"
)
{
	const auto plan = make_plan(
		make_descriptor({ 5 }),
		make_descriptor({ 5, 6 }),
		{ 1 }
	);

	const auto passes = plan.get_passes();
	REQUIRE( passes.size() == 1 );
	CHECK( passes[0].source == cuda::reduction_source::operands );
	CHECK( passes[0].sink == cuda::reduction_sink::outputs );
	CHECK( passes[0].kept_count == 5 );
	CHECK( passes[0].reduced_count == 6 );
	CHECK( passes[0].fold_count == 6 );
	CHECK( plan.get_scratch_slot_count() == 0 );
	CHECK( plan.get_kept_layout().get_number_of_operands() == 2 );
	CHECK( plan.get_reduced_layout().get_number_of_operands() == 1 );
}

TEST_CASE(
	"a reduction_plan should leave the chunks of a split run in scratch and "
	"merge them",
	"[reduction_plan]"
)
{
	const std::uint64_t reduced_count = std::uint64_t(1) << 22;
	const auto plan = make_plan(
		make_descriptor({ 4 }),
		make_descriptor({ std::size_t(reduced_count), 4 }),
		{ 0 }
	);

	const auto passes = plan.get_passes();
	REQUIRE( passes.size() == 2 );
	CHECK( passes[0].source == cuda::reduction_source::operands );
	CHECK( passes[0].sink == cuda::reduction_sink::scratch );
	CHECK( passes[0].fold_count == reduced_count );
	CHECK( passes[1].source == cuda::reduction_source::scratch );
	CHECK( passes[1].sink == cuda::reduction_sink::outputs );
	CHECK( passes[1].reduced_count == passes[0].chunk_count );
	CHECK( passes[1].fold_count == reduced_count );
	CHECK( plan.get_scratch_slot_count() == 4 * passes[0].chunk_count );
}

TEST_CASE(
	"make_reduction_pass should leave no more chunks than one pass merges",
	"[reduction_plan]"
)
{
	for (std::uint64_t kept_count = 1; kept_count <= (1U << 24);
		kept_count *= 2)
	{
		for (std::uint64_t reduced_count = 1; reduced_count <= (1U << 30);
			reduced_count *= 4)
		{
			INFO( kept_count << " kept, " << reduced_count << " reduced" );
			const auto pass = cuda::make_reduction_pass(
				kept_count,
				reduced_count,
				cuda::reduction_source::operands
			);
			const auto merge = cuda::make_reduction_pass(
				kept_count,
				pass.chunk_count,
				cuda::reduction_source::scratch
			);

			CHECK( merge.chunk_count == 1 );
			CHECK( pass.chunk_size * pass.chunk_count >= reduced_count );
			CHECK(
				pass.chunk_size * (pass.chunk_count - 1) < reduced_count
			);
		}
	}
}

TEST_CASE(
	"a reduction_plan should go through scratch when the host walks reduced "
	"axes",
	"[reduction_plan]"
)
{
	const auto rank = cuda::flat_layout<1>::max_rank + 1;
	const auto input = make_alternating_layout(rank);
	std::vector<std::size_t> axes(rank);
	for (std::size_t axis = 0; axis < rank; ++axis)
	{
		axes[axis] = axis;
	}

	const auto plan = make_plan(
		make_descriptor(std::vector<std::size_t>()),
		make_descriptor(input),
		axes
	);

	CHECK( plan.get_reduced_layout().get_launch_count() == 2 );
	const auto passes = plan.get_passes();
	REQUIRE( passes.size() == 2 );
	CHECK( passes[0].sink == cuda::reduction_sink::scratch );
	CHECK( passes[0].chunk_count == 1 );
	CHECK( passes[0].fold_count == std::uint64_t(1) << rank );
	CHECK( passes[1].source == cuda::reduction_source::scratch );
	CHECK( passes[1].reduced_count == 1 );
	CHECK( plan.get_scratch_slot_count() == 1 );
}

TEST_CASE(
	"a reduction_plan should fold no elements in one pass",
	"[reduction_plan]"
)
{
	const auto plan = make_plan(
		make_descriptor({ 3 }),
		make_descriptor({ 3, 0 }),
		{ 1 }
	);

	const auto passes = plan.get_passes();
	REQUIRE( passes.size() == 1 );
	CHECK( passes[0].reduced_count == 0 );
	CHECK( passes[0].fold_count == 0 );
	CHECK( passes[0].sink == cuda::reduction_sink::outputs );
	CHECK( plan.get_kept_layout().get_launch_count() == 1 );
}

TEST_CASE(
	"a reduction_plan should launch nothing without kept elements",
	"[reduction_plan]"
)
{
	const auto plan = make_plan(
		make_descriptor(std::vector<std::size_t>{ 0 }),
		make_descriptor({ 0, 7 }),
		{ 1 }
	);

	CHECK( plan.get_kept_layout().get_launch_count() == 0 );
}

TEST_CASE(
	"make_reduction_pass should give a tile whose lanes go first as many "
	"lanes as the kept elements, rounded up to a power of two",
	"[reduction_plan]"
)
{
	const auto few = cuda::make_reduction_pass(
		4,
		1U << 20,
		cuda::reduction_source::operands,
		cuda::reduction_order::lanes_first
	);
	const auto some = cuda::make_reduction_pass(
		100,
		1U << 20,
		cuda::reduction_source::operands,
		cuda::reduction_order::lanes_first
	);
	const auto many = cuda::make_reduction_pass(
		300,
		1U << 20,
		cuda::reduction_source::operands,
		cuda::reduction_order::lanes_first
	);
	const auto short_runs = cuda::make_reduction_pass(
		4,
		8,
		cuda::reduction_source::operands,
		cuda::reduction_order::lanes_first
	);

	CHECK( few.order == cuda::reduction_order::lanes_first );
	CHECK( few.rows == REXLIB_CUDA_BLOCK_SIZE / 4 );
	CHECK( some.order == cuda::reduction_order::lanes_first );
	CHECK( some.rows == REXLIB_CUDA_BLOCK_SIZE / 128 );
	CHECK( many.order == cuda::reduction_order::rows_first );
	CHECK( many.rows == 1 );
	CHECK( short_runs.order == cuda::reduction_order::rows_first );
	CHECK( short_runs.rows == 1 );
}

TEST_CASE(
	"a reduction_plan should put the lanes first where the kept axis is "
	"closer in memory than the reduced one",
	"[reduction_plan]"
)
{
	const auto along_outer = make_plan(
		make_descriptor({ 4 }),
		make_descriptor({ 1U << 20, 4 }),
		{ 0 }
	);
	const auto along_inner = make_plan(
		make_descriptor({ 4 }),
		make_descriptor({ 4, 1U << 20 }),
		{ 1 }
	);

	const auto outer = along_outer.get_passes();
	const auto inner = along_inner.get_passes();
	REQUIRE( outer.size() == 2 );
	CHECK( outer[0].order == cuda::reduction_order::lanes_first );
	CHECK( outer[0].rows == REXLIB_CUDA_BLOCK_SIZE / 4 );
	// The merging pass reads the accumulators of each kept element
	// together.
	CHECK( outer[1].order == cuda::reduction_order::rows_first );
	REQUIRE_FALSE( inner.empty() );
	CHECK( inner[0].order == cuda::reduction_order::rows_first );
	CHECK( inner[0].rows == REXLIB_CUDA_BLOCK_SIZE );
}

TEST_CASE(
	"a reduction_plan should step a counter by one byte per position along "
	"the reduced axes",
	"[reduction_plan]"
)
{
	// The axes 0 and 2 of a 2 x 3 x 4 input, counted in row-major order:
	// along axis 2 a step of one position, along axis 0 one of four.
	const auto plan = make_plan(
		make_descriptor({ 3 }),
		make_descriptor({ 2, 3, 4 }),
		{ 2, 0 },
		true
	);

	const auto &reduced = plan.get_reduced_layout();
	REQUIRE( reduced.get_kernel_rank() == 2 );
	CHECK( reduced.get_stride(0, 0) == 4 );
	CHECK( reduced.get_stride(1, 0) == 1 );
	CHECK( reduced.get_stride(0, 1) == 48 );
	CHECK( reduced.get_stride(1, 1) == 4 );
	CHECK( plan.get_kept_layout().get_kernel_element_count() == 3 );
}

TEST_CASE(
	"a reduction_plan should place a counter at every index once across the "
	"launches of the host",
	"[reduction_plan]"
)
{
	// More reduced axes than a kernel takes, none of which merge: the host
	// walks one, and the counter's offset of each launch carries it.
	const auto rank = cuda::flat_layout<2>::max_rank + 1;
	const auto input = make_alternating_layout(rank);
	std::vector<std::size_t> axes(rank);
	for (std::size_t axis = 0; axis < rank; ++axis)
	{
		axes[axis] = axis;
	}

	const auto plan = make_plan(
		make_descriptor(std::vector<std::size_t>()),
		make_descriptor(input),
		axes,
		true
	);

	const auto &reduced = plan.get_reduced_layout();
	REQUIRE( reduced.get_launch_count() == 2 );
	const std::uint64_t count = std::uint64_t(1) << rank;
	std::vector<bool> is_seen(count, false);
	std::uint64_t seen = 0;
	for (std::size_t launch = 0; launch < 2; ++launch)
	{
		const auto layout = reduced.make_flat_layout<2>(launch);
		for (std::uint64_t element = 0;
			element < reduced.get_kernel_element_count(); ++element)
		{
			auto offset = layout.get_offset(1);
			auto rest = element;
			for (std::size_t axis = 0; axis < layout.get_rank(); ++axis)
			{
				const auto extent = layout.get_extent(axis);
				offset += static_cast<std::int64_t>(rest % extent) *
					layout.get_stride(1, axis);
				rest /= extent;
			}
			REQUIRE( offset >= 0 );
			REQUIRE( static_cast<std::uint64_t>(offset) < count );
			if (!is_seen[static_cast<std::size_t>(offset)])
			{
				is_seen[static_cast<std::size_t>(offset)] = true;
				++seen;
			}
		}
	}
	CHECK( seen == count );
}
