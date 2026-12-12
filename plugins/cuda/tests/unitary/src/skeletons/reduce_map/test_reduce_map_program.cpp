// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/reduce_map/reduce_map_launcher.hpp>
#include <skeletons/reduce_map/reduce_map_plan.hpp>
#include <skeletons/reduce_map/reduce_map_program.hpp>

#include <config.hpp>
#include <hardware/caching_allocator/cuda_buffer.hpp>
#include <hardware/device_profile.hpp>
#include <hardware/launch_context.hpp>
#include <loops/flat_layout.hpp>
#include <loops/launch_geometry.hpp>
#include <loops/reduction_pass.hpp>

#include "../../hardware/caching_allocator/test_caching_allocator.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduce_map_layout_plan.hpp>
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

/// What a launcher was called with: a pass of the reduction or a launch of
/// the map.
struct recorded_launch
{
	bool is_map;
	cuda::reduction_pass pass;
	std::uint64_t map_count;
	void *output;
	std::array<const void*, 2> inputs;
	void *scratch;
};

std::vector<recorded_launch>& get_launches()
{
	static std::vector<recorded_launch> launches;
	return launches;
}

/// A reduction launcher that launches nothing and records its arguments.
void record_reduction(
	cudaStream_t /*stream*/,
	unsigned /*grid_size*/,
	const cuda::reduction_pass &pass,
	const cuda::flat_layout<2>& /*kept*/,
	const cuda::flat_layout<1>& /*reduced*/,
	void *output,
	const std::array<const void*, 1> &inputs,
	void *scratch
)
{
	get_launches().push_back(
		{ false, pass, 0, output, { inputs[0], nullptr }, scratch }
	);
}

/// A map launcher that launches nothing and records its arguments.
void record_map(
	cudaStream_t /*stream*/,
	const cuda::launch_geometry& /*geometry*/,
	const cuda::flat_layout<3> &layout,
	const std::array<void*, 1> &outputs,
	const std::array<const void*, 2> &inputs
)
{
	get_launches().push_back(
		{
			true,
			cuda::reduction_pass(),
			layout.get_element_count(),
			outputs[0],
			inputs,
			nullptr
		}
	);
}

/// Launchers of 16 byte accumulators aligned to 8 bytes, and of 8 byte
/// statistics aligned to 4 bytes.
constexpr cuda::reduce_map_launcher<1, 1> recording_launcher = {
	{ &record_reduction, 16, 8 },
	&record_map,
	8,
	4
};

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
		recording_launcher.statistics_size
	);
}

/// The buffers of a reduce-map of one input, and its launch. The recording
/// launchers read none of them, so they are small whatever the plan.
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

	void launch(const cuda::reduce_map_program<1, 1> &program) const
	{
		const std::array<std::shared_ptr<buffer>, 1> outputs = {
			m_operands[0]
		};
		const std::array<std::shared_ptr<const buffer>, 1> inputs = {
			m_operands[1]
		};
		const auto requirements = program.get_scratch_requirements();
		const std::vector<std::shared_ptr<buffer>> scratch(
			m_operands.begin() + 2,
			m_operands.begin() + 2 + requirements.size()
		);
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
	std::array<std::shared_ptr<buffer>, 4> m_operands;
};

} // anonymous namespace

TEST_CASE(
	"a reduce_map_program should reduce into the statistics and then map "
	"with them",
	"[reduce_map_program]"
)
{
	const cuda::reduce_map_program<1, 1> program(
		make_plan({ 5, 6 }, { 1 }),
		recording_launcher
	);

	const auto requirements = program.get_scratch_requirements();
	REQUIRE( requirements.size() == 1 );
	CHECK( requirements[0].get_size() == 5 * 8 );
	CHECK(
		requirements[0].get_alignment() ==
		std::max<std::size_t>(4, REXLIB_CUDA_COALESCE_ALIGN_BYTES)
	);
	CHECK(
		requirements[0].get_affinity() == memory_resource_affinity::device
	);

	const program_fixture fixture;
	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 2 );
	CHECK( !launches[0].is_map );
	CHECK( launches[0].pass.sink == cuda::reduction_sink::outputs );
	CHECK( launches[0].pass.fold_count == 6 );
	CHECK( launches[0].output == fixture.get_device_ptr(2) );
	CHECK( launches[0].inputs[0] == fixture.get_device_ptr(1) );
	CHECK( launches[0].scratch == nullptr );

	CHECK( launches[1].is_map );
	CHECK( launches[1].map_count == 30 );
	CHECK( launches[1].output == fixture.get_device_ptr(0) );
	CHECK( launches[1].inputs[0] == fixture.get_device_ptr(1) );
	CHECK( launches[1].inputs[1] == fixture.get_device_ptr(2) );
}

TEST_CASE(
	"a reduce_map_program should require scratch for the accumulators of "
	"split chunks after that of the statistics",
	"[reduce_map_program]"
)
{
	auto plan = make_plan({ 1U << 22, 4 }, { 0 });
	const auto slot_count =
		plan.get_reduction_plan().get_scratch_slot_count();
	REQUIRE( slot_count > 4 );
	const cuda::reduce_map_program<1, 1> program(
		std::move(plan),
		recording_launcher
	);

	const auto requirements = program.get_scratch_requirements();
	REQUIRE( requirements.size() == 2 );
	CHECK( requirements[0].get_size() == 4 * 8 );
	CHECK( requirements[1].get_size() == slot_count * 16 );
	CHECK(
		requirements[1].get_alignment() ==
		std::max<std::size_t>(8, REXLIB_CUDA_COALESCE_ALIGN_BYTES)
	);

	const program_fixture fixture;
	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 3 );
	for (std::size_t i = 0; i < 2; ++i)
	{
		CHECK( !launches[i].is_map );
		CHECK( launches[i].output == fixture.get_device_ptr(2) );
		CHECK( launches[i].scratch == fixture.get_device_ptr(3) );
	}
	CHECK( launches[1].pass.sink == cuda::reduction_sink::outputs );
	CHECK( launches[2].is_map );
	CHECK( launches[2].inputs[1] == fixture.get_device_ptr(2) );
}

TEST_CASE(
	"a reduce_map_program should launch nothing without blocks",
	"[reduce_map_program]"
)
{
	const cuda::reduce_map_program<1, 1> program(
		make_plan({ 0, 6 }, { 1 }),
		recording_launcher
	);
	CHECK( program.get_scratch_requirements().empty() );

	const program_fixture fixture;
	fixture.launch(program);

	CHECK( get_launches().empty() );
}
