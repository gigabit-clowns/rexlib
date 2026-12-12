// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/scan/scan_launcher.hpp>
#include <skeletons/scan/scan_plan.hpp>
#include <skeletons/scan/scan_program.hpp>

#include <config.hpp>
#include <hardware/caching_allocator/cuda_buffer.hpp>
#include <hardware/device_profile.hpp>
#include <hardware/launch_context.hpp>
#include <loops/flat_layout.hpp>
#include <loops/reduction_pass.hpp>
#include <loops/scan_pass.hpp>

#include "../../hardware/caching_allocator/test_caching_allocator.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

/// What a launcher was called with, in the order of the calls: the
/// reductions of the chunks and the scan passes alike.
struct recorded_launch
{
	bool is_reduction;
	unsigned grid_size;
	cuda::reduction_pass reduction;
	cuda::scan_pass scan;
	cuda::flat_layout<2> lines;
	cuda::flat_layout<1> axis;
	std::array<std::int64_t, 2> axis_strides;
	void *output;
	const void *input;
	void *scratch;
};

std::vector<recorded_launch>& get_launches()
{
	static std::vector<recorded_launch> launches;
	return launches;
}

void record_reduction(
	cudaStream_t /*stream*/,
	unsigned grid_size,
	const cuda::reduction_pass &pass,
	const cuda::flat_layout<2> &kept,
	const cuda::flat_layout<1> &reduced,
	void *output,
	const std::array<const void*, 1> &inputs,
	void *scratch
)
{
	recorded_launch launch{};
	launch.is_reduction = true;
	launch.grid_size = grid_size;
	launch.reduction = pass;
	launch.lines = kept;
	launch.axis = reduced;
	launch.output = output;
	launch.input = inputs[0];
	launch.scratch = scratch;
	get_launches().push_back(launch);
}

void record_scan(
	cudaStream_t /*stream*/,
	unsigned grid_size,
	const cuda::scan_pass &pass,
	const cuda::flat_layout<2> &lines,
	const std::array<std::int64_t, 2> &axis_strides,
	void *output,
	const void *input,
	void *scratch
)
{
	recorded_launch launch{};
	launch.is_reduction = false;
	launch.grid_size = grid_size;
	launch.scan = pass;
	launch.lines = lines;
	launch.axis_strides = axis_strides;
	launch.output = output;
	launch.input = input;
	launch.scratch = scratch;
	get_launches().push_back(launch);
}

/// Launchers of 8 byte accumulators aligned to 8 bytes.
constexpr cuda::scan_launcher recording_launcher = {
	{ &record_reduction, 8, 8 },
	&record_scan
};

strided_layout make_contiguous(std::vector<std::size_t> extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

/// The plan of a scan of one float input into one float output.
cuda::scan_plan make_plan(
	const strided_layout &output,
	const strided_layout &input,
	std::size_t axis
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
		std::numeric_limits<std::size_t>::max()
	);
	return cuda::scan_plan(layouts, 4, 4);
}

/// The buffers of a scan, and its launch. The recording launchers read
/// none of them, so they are small whatever the plan.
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

	void launch(const cuda::scan_program &program) const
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

} // anonymous namespace

TEST_CASE(
	"a scan_program should scan short lines in one launch without scratch",
	"[scan_program]"
)
{
	const program_fixture fixture;
	const auto layout = make_contiguous({ 1000, 64 });
	const cuda::scan_program program(
		make_plan(layout, layout, 1),
		recording_launcher
	);

	CHECK( program.get_scratch_requirements().empty() );

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 1 );
	CHECK_FALSE( launches[0].is_reduction );
	CHECK( launches[0].grid_size > 0 );
	CHECK( launches[0].output == fixture.get_device_ptr(0) );
	CHECK( launches[0].input == fixture.get_device_ptr(1) );
	CHECK( launches[0].scratch == nullptr );
	CHECK( launches[0].axis_strides[0] == 4 );
}

TEST_CASE(
	"a scan_program should reduce the chunks of long lines into scratch "
	"before it scans them",
	"[scan_program]"
)
{
	const program_fixture fixture;
	const auto layout = make_contiguous({ std::size_t(1) << 20 });
	auto plan = make_plan(layout, layout, 0);
	const auto slots = plan.get_scratch_slot_count();
	const cuda::scan_program program(std::move(plan), recording_launcher);

	const auto requirements = program.get_scratch_requirements();
	REQUIRE( requirements.size() == 1 );
	CHECK( requirements[0].get_size() == slots * 8 );
	CHECK(
		requirements[0].get_affinity() == memory_resource_affinity::device
	);

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 3 );
	CHECK( launches[0].is_reduction );
	CHECK(
		launches[0].reduction.sink == cuda::reduction_sink::scratch
	);
	CHECK( launches[0].axis.get_rank() == 1 );
	CHECK( launches[0].scratch == fixture.get_device_ptr(2) );
	CHECK_FALSE( launches[1].is_reduction );
	CHECK( launches[1].scan.source == cuda::reduction_source::scratch );
	CHECK_FALSE( launches[2].is_reduction );
	CHECK( launches[2].scan.seeded );
	CHECK( launches[2].scratch == fixture.get_device_ptr(2) );
}

TEST_CASE(
	"a scan_program should hand the reduction of the chunks the input first "
	"and the scan passes the output first",
	"[scan_program]"
)
{
	const program_fixture fixture;
	const std::vector<std::size_t> extents = { 2, std::size_t(1) << 20 };
	const std::vector<std::ptrdiff_t> strides = { 1 << 20, 1 };
	const auto output = strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		3
	);
	const cuda::scan_program program(
		make_plan(output, make_contiguous(extents), 1),
		recording_launcher
	);

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 3 );
	CHECK( launches[0].lines.get_offset(0) == 0 );
	CHECK( launches[0].lines.get_offset(1) == 3 * 4 );
	CHECK( launches[2].lines.get_offset(0) == 3 * 4 );
	CHECK( launches[2].lines.get_offset(1) == 0 );
}

TEST_CASE(
	"a scan_program should launch nothing without elements",
	"[scan_program]"
)
{
	const program_fixture fixture;
	const auto layout = make_contiguous({ 5, 0 });
	const cuda::scan_program program(
		make_plan(layout, layout, 1),
		recording_launcher
	);

	CHECK( program.get_scratch_requirements().empty() );

	fixture.launch(program);

	CHECK( get_launches().empty() );
}
