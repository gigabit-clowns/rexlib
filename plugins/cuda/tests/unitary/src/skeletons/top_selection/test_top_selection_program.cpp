// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/top_selection/top_selection_launcher.hpp>
#include <skeletons/top_selection/top_selection_plan.hpp>
#include <skeletons/top_selection/top_selection_program.hpp>

#include <config.hpp>
#include <hardware/caching_allocator/cuda_buffer.hpp>
#include <hardware/device_profile.hpp>
#include <hardware/launch_context.hpp>
#include <loops/flat_layout.hpp>
#include <loops/reduction_pass.hpp>
#include <loops/top_selection_pass.hpp>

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

/// What a launcher was called with, in the order of the calls: the passes
/// and the sorts of groups alike.
struct recorded_launch
{
	bool is_sort;
	unsigned grid_size;
	cuda::top_selection_pass pass;
	cuda::top_selection_sort_pass sort;
	cuda::flat_layout<3> lines;
	std::array<std::int64_t, 3> axis_strides;
	cuda::top_selection_memory memory;
};

std::vector<recorded_launch>& get_launches()
{
	static std::vector<recorded_launch> launches;
	return launches;
}

void record_select(
	cudaStream_t /*stream*/,
	unsigned grid_size,
	const cuda::top_selection_pass &pass,
	const cuda::flat_layout<3> &lines,
	const std::array<std::int64_t, 3> &axis_strides,
	const cuda::top_selection_memory &memory
)
{
	recorded_launch launch{};
	launch.is_sort = false;
	launch.grid_size = grid_size;
	launch.pass = pass;
	launch.lines = lines;
	launch.axis_strides = axis_strides;
	launch.memory = memory;
	get_launches().push_back(launch);
}

void record_sort(
	cudaStream_t /*stream*/,
	const cuda::top_selection_sort_pass &pass,
	const cuda::flat_layout<3> &lines,
	const std::array<std::int64_t, 3> &axis_strides,
	const cuda::top_selection_memory &memory
)
{
	recorded_launch launch{};
	launch.is_sort = true;
	launch.sort = pass;
	launch.lines = lines;
	launch.axis_strides = axis_strides;
	launch.memory = memory;
	get_launches().push_back(launch);
}

/// Sizes the storage of a sort at 4 bytes an entry.
std::size_t size_storage(std::uint64_t entry_count)
{
	return 4 * entry_count;
}

constexpr cuda::top_selection_launcher recording_launcher = {
	&record_select,
	&record_sort,
	&size_storage
};

strided_layout make_contiguous(std::vector<std::size_t> extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

/// The plan of a selection of k of the float elements of a contiguous
/// source along an axis.
cuda::top_selection_plan make_plan(
	std::vector<std::size_t> extents,
	std::size_t axis,
	std::size_t kept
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
		std::numeric_limits<std::size_t>::max()
	);
	return cuda::top_selection_plan(layouts, 4, 32);
}

/// The buffers of a selection, and its launch. The recording launchers
/// read none of them, so they are small whatever the plan.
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

	void launch(const cuda::top_selection_program &program) const
	{
		const std::array<std::shared_ptr<buffer>, 2> outputs = {
			m_operands[0],
			m_operands[1]
		};
		const std::array<std::shared_ptr<const buffer>, 1> inputs = {
			m_operands[2]
		};
		std::vector<std::shared_ptr<buffer>> scratch;
		const auto requirements = program.get_scratch_requirements();
		for (std::size_t index = 0; index < requirements.size(); ++index)
		{
			scratch.push_back(m_operands[3 + index]);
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
	std::array<std::shared_ptr<buffer>, 7> m_operands;
};

} // anonymous namespace

TEST_CASE(
	"a top_selection_program should select short lines in one launch "
	"without scratch",
	"[top_selection_program]"
)
{
	const program_fixture fixture;
	const cuda::top_selection_program program(
		make_plan({ 1000, 64 }, 1, 4),
		recording_launcher
	);

	CHECK( program.get_scratch_requirements().empty() );

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 1 );
	CHECK_FALSE( launches[0].is_sort );
	// A warp a line.
	const unsigned warps = REXLIB_CUDA_BLOCK_SIZE / 32;
	CHECK(
		launches[0].grid_size ==
		std::min<unsigned>(
			(1000 + warps - 1) / warps,
			4 * REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR
		)
	);
	CHECK( launches[0].pass.regime == cuda::top_selection_regime::warp );
	CHECK( launches[0].memory.values == fixture.get_device_ptr(0) );
	CHECK( launches[0].memory.indices == fixture.get_device_ptr(1) );
	CHECK( launches[0].memory.source == fixture.get_device_ptr(2) );
	CHECK( launches[0].memory.run_values[0] == nullptr );
	CHECK( launches[0].memory.sort_entries == nullptr );
	CHECK( launches[0].axis_strides[1] == 8 );
}

TEST_CASE(
	"a top_selection_program should keep the runs of the partitions of a "
	"long line in scratch, values and positions apart",
	"[top_selection_program]"
)
{
	const program_fixture fixture;
	auto plan = make_plan({ std::size_t(1) << 20 }, 0, 64);
	const auto slots = plan.get_run_slot_count(0);
	const cuda::top_selection_program program(
		std::move(plan),
		recording_launcher
	);

	const auto requirements = program.get_scratch_requirements();
	REQUIRE( requirements.size() == 2 );
	CHECK( requirements[0].get_size() == slots * 4 );
	CHECK( requirements[1].get_size() == slots * 8 );
	CHECK( requirements[1].get_alignment() % 8 == 0 );
	CHECK(
		requirements[0].get_affinity() == memory_resource_affinity::device
	);

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 2 );
	CHECK( launches[0].pass.sink == cuda::reduction_sink::scratch );
	CHECK(
		launches[0].grid_size ==
		std::min<unsigned>(
			launches[0].pass.partition_count,
			4 * REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR
		)
	);
	CHECK( launches[1].pass.source == cuda::reduction_source::scratch );
	CHECK( launches[1].memory.run_values[0] == fixture.get_device_ptr(3) );
	CHECK(
		static_cast<void*>(launches[1].memory.run_positions[0]) ==
		fixture.get_device_ptr(4)
	);
	CHECK( launches[1].memory.run_values[1] == nullptr );
}

TEST_CASE(
	"a top_selection_program should stage and sort when more elements are "
	"kept than a block holds",
	"[top_selection_program]"
)
{
	const program_fixture fixture;
	const cuda::top_selection_program program(
		make_plan({ 2, 4096 }, 1, 2000),
		recording_launcher
	);

	const auto requirements = program.get_scratch_requirements();
	REQUIRE( requirements.size() == 2 );
	CHECK(
		requirements[0].get_size() ==
		2 * 4096 * cuda::make_top_selection_sort_entry_size(4)
	);
	CHECK( requirements[1].get_size() == 4 * 2 * 4096 );

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 1 );
	CHECK( launches[0].is_sort );
	CHECK( launches[0].sort.first_line == 0 );
	CHECK( launches[0].sort.line_count == 2 );
	CHECK( launches[0].sort.length == 4096 );
	CHECK( launches[0].sort.kept == 2000 );
	CHECK( launches[0].sort.sort_storage_bytes == 4 * 2 * 4096 );
	CHECK( launches[0].sort.stage_grid_size > 0 );
	CHECK( launches[0].sort.gather_grid_size > 0 );
	CHECK( launches[0].memory.sort_entries == fixture.get_device_ptr(3) );
	CHECK( launches[0].memory.sort_storage == fixture.get_device_ptr(4) );
}

TEST_CASE(
	"a top_selection_program should sort large lines a group at a time",
	"[top_selection_program]"
)
{
	const program_fixture fixture;
	const cuda::top_selection_program program(
		make_plan({ 3, std::size_t(1) << 22 }, 1, 2000),
		recording_launcher
	);

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 3 );
	for (std::size_t index = 0; index < launches.size(); ++index)
	{
		CHECK( launches[index].is_sort );
		CHECK( launches[index].sort.first_line == index );
		CHECK( launches[index].sort.line_count == 1 );
	}
}

TEST_CASE(
	"a top_selection_program should launch nothing when nothing is kept",
	"[top_selection_program]"
)
{
	const program_fixture fixture;
	const cuda::top_selection_program program(
		make_plan({ 5, 3000 }, 1, 0),
		recording_launcher
	);

	CHECK( program.get_scratch_requirements().empty() );

	fixture.launch(program);

	CHECK( get_launches().empty() );
}
