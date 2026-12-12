// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/reduction/reduction_launcher.hpp>
#include <skeletons/reduction/reduction_plan.hpp>
#include <skeletons/reduction/reduction_program.hpp>

#include <config.hpp>
#include <hardware/caching_allocator/cuda_buffer.hpp>
#include <hardware/device_profile.hpp>
#include <hardware/launch_context.hpp>
#include <loops/flat_layout.hpp>
#include <loops/reduction_pass.hpp>

#include "../../hardware/caching_allocator/test_caching_allocator.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

using namespace rexlib;

namespace
{

/// What a launcher was called with.
struct recorded_launch
{
	cudaStream_t stream;
	unsigned grid_size;
	cuda::reduction_pass pass;
	cuda::flat_layout<2> kept;
	cuda::flat_layout<1> reduced;
	void *output;
	std::array<const void*, 1> inputs;
	void *scratch;
};

std::vector<recorded_launch>& get_launches()
{
	static std::vector<recorded_launch> launches;
	return launches;
}

/// A launcher that launches nothing and records its arguments.
void record_launch(
	cudaStream_t stream,
	unsigned grid_size,
	const cuda::reduction_pass &pass,
	const cuda::flat_layout<2> &kept,
	const cuda::flat_layout<1> &reduced,
	void *output,
	const std::array<const void*, 1> &inputs,
	void *scratch
)
{
	get_launches().push_back(
		{ stream, grid_size, pass, kept, reduced, output, inputs, scratch }
	);
}

/// A launcher of 8 byte accumulators aligned to 8 bytes.
constexpr cuda::reduction_launcher<1> recording_launcher = {
	&record_launch, 8, 8
};

/// The plan of a reduction of one float input into one float output.
cuda::reduction_plan make_plan(
	const strided_layout &input,
	std::vector<std::size_t> axes
)
{
	std::vector<std::size_t> extents;
	input.get_extents(extents);
	std::vector<std::size_t> output_extents;
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		bool is_reduced = false;
		for (const auto reduced : axes)
		{
			is_reduced = is_reduced || reduced == axis;
		}
		if (!is_reduced)
		{
			output_extents.push_back(extents[axis]);
		}
	}
	const std::array<operand_descriptor, 1> outputs = {{
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(output_extents)),
			numerical_type::float32
		)
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		operand_descriptor(input, numerical_type::float32)
	}};
	const reduction_layout_plan layouts(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false
	);
	const std::array<std::size_t, 1> input_sizes = { 4 };
	return cuda::reduction_plan(layouts, make_span(input_sizes), 4, 0);
}

strided_layout make_contiguous(std::vector<std::size_t> extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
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

/// The buffers of a reduction of one input, and its launch. The recording
/// launcher reads none of them, so they are small whatever the plan.
class program_fixture
{
public:
	program_fixture()
		: m_profile(std::make_shared<const cuda::device_profile>(4, 65535))
	{
		get_launches().clear();
		command_token pending;
		for (auto &operand : m_operands)
		{
			operand = m_allocator.get().allocate_for_timeline(
				1024,
				256,
				nullptr,
				pending
			);
		}
	}

	void launch(const cuda::reduction_program<1> &program) const
	{
		const std::array<std::shared_ptr<buffer>, 1> outputs = {
			m_operands[0]
		};
		const std::array<std::shared_ptr<const buffer>, 1> inputs = {
			m_operands[1]
		};
		std::vector<std::shared_ptr<buffer>> scratch;
		if (!program.get_scratch_requirements().empty())
		{
			scratch.push_back(m_operands[2]);
		}
		program.launch(
			make_span(outputs),
			make_span(inputs),
			make_span(scratch),
			cuda::launch_context(cudaStreamPerThread, m_profile)
		);
	}

	void* get_device_ptr(std::size_t operand) const
	{
		return cuda::cuda_buffer::cast(*m_operands[operand]).get_device_ptr();
	}

private:
	cuda::caching_allocator_fixture m_allocator;
	std::shared_ptr<const cuda::device_profile> m_profile;
	std::array<std::shared_ptr<buffer>, 3> m_operands;
};

} // namespace

TEST_CASE(
	"a reduction_program should launch one pass into the outputs when it "
	"needs no scratch",
	"[reduction_program]"
)
{
	const cuda::reduction_program<1> program(
		make_plan(make_contiguous({ 5, 6 }), { 1 }),
		recording_launcher
	);
	CHECK( program.get_scratch_requirements().empty() );

	const program_fixture fixture;
	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 1 );
	CHECK( launches[0].stream == cudaStreamPerThread );
	CHECK( launches[0].grid_size != 0 );
	CHECK( launches[0].pass.source == cuda::reduction_source::operands );
	CHECK( launches[0].pass.sink == cuda::reduction_sink::outputs );
	CHECK( !launches[0].pass.accumulate );
	CHECK( launches[0].pass.fold_count == 6 );
	CHECK( launches[0].kept.get_element_count() == 5 );
	CHECK( launches[0].reduced.get_element_count() == 6 );
	CHECK( launches[0].output == fixture.get_device_ptr(0) );
	CHECK( launches[0].inputs[0] == fixture.get_device_ptr(1) );
	CHECK( launches[0].scratch == nullptr );
}

TEST_CASE(
	"a reduction_program should require device scratch for split chunks "
	"and merge them in a second pass",
	"[reduction_program]"
)
{
	auto plan = make_plan(make_contiguous({ 1U << 22, 4 }), { 0 });
	const auto slot_count = plan.get_scratch_slot_count();
	REQUIRE( slot_count > 4 );
	const cuda::reduction_program<1> program(
		std::move(plan),
		recording_launcher
	);

	const auto requirements = program.get_scratch_requirements();
	REQUIRE( requirements.size() == 1 );
	CHECK( requirements[0].get_size() == slot_count * 8 );
	CHECK(
		requirements[0].get_alignment() ==
		std::max<std::size_t>(8, REXLIB_CUDA_COALESCE_ALIGN_BYTES)
	);
	CHECK(
		requirements[0].get_affinity() == memory_resource_affinity::device
	);

	const program_fixture fixture;
	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 2 );
	CHECK( launches[0].pass.source == cuda::reduction_source::operands );
	CHECK( launches[0].pass.sink == cuda::reduction_sink::scratch );
	CHECK( !launches[0].pass.accumulate );
	CHECK( launches[1].pass.source == cuda::reduction_source::scratch );
	CHECK( launches[1].pass.sink == cuda::reduction_sink::outputs );
	CHECK( !launches[1].pass.accumulate );
	CHECK( launches[1].pass.reduced_count == launches[0].pass.chunk_count );
	CHECK( launches[1].pass.fold_count == (1U << 22) );
	for (const auto &launch : launches)
	{
		CHECK( launch.scratch == fixture.get_device_ptr(2) );
		CHECK( launch.output == fixture.get_device_ptr(0) );
	}
}

TEST_CASE(
	"a reduction_program should accumulate the reduced positions the host "
	"walks into the same slots",
	"[reduction_program]"
)
{
	std::vector<std::size_t> axes(17);
	for (std::size_t axis = 0; axis < axes.size(); ++axis)
	{
		axes[axis] = axis;
	}
	const cuda::reduction_program<1> program(
		make_plan(make_alternating_layout(17), axes),
		recording_launcher
	);
	REQUIRE( program.get_scratch_requirements().size() == 1 );

	const program_fixture fixture;
	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 3 );
	CHECK( launches[0].pass.source == cuda::reduction_source::operands );
	CHECK( !launches[0].pass.accumulate );
	CHECK( launches[1].pass.source == cuda::reduction_source::operands );
	CHECK( launches[1].pass.accumulate );
	CHECK(
		launches[0].reduced.get_offset(0) != launches[1].reduced.get_offset(0)
	);
	CHECK( launches[2].pass.source == cuda::reduction_source::scratch );
	CHECK( launches[2].pass.sink == cuda::reduction_sink::outputs );
	CHECK( launches[2].pass.fold_count == (1U << 17) );
}

TEST_CASE(
	"a reduction_program should launch once over empty reduced axes",
	"[reduction_program]"
)
{
	const cuda::reduction_program<1> program(
		make_plan(make_contiguous({ 3, 0 }), { 1 }),
		recording_launcher
	);
	CHECK( program.get_scratch_requirements().empty() );

	const program_fixture fixture;
	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 1 );
	CHECK( launches[0].pass.reduced_count == 0 );
	CHECK( launches[0].pass.fold_count == 0 );
	CHECK( launches[0].pass.sink == cuda::reduction_sink::outputs );
	// No axis of extent 0 for the kernel to step along.
	CHECK( launches[0].reduced.get_rank() == 0 );
}

TEST_CASE(
	"a reduction_program should launch nothing when there are no outputs",
	"[reduction_program]"
)
{
	const cuda::reduction_program<1> program(
		make_plan(make_contiguous({ 0, 6 }), { 1 }),
		recording_launcher
	);

	const program_fixture fixture;
	fixture.launch(program);

	CHECK( get_launches().empty() );
}
