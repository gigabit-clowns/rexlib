// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/elementwise/elementwise_program.hpp>

#include <hardware/caching_allocator/cuda_buffer.hpp>
#include <hardware/device_profile.hpp>
#include <hardware/launch_context.hpp>
#include <hardware/stream_program.hpp>
#include <loops/flat_layout.hpp>
#include <loops/kernel_layout.hpp>
#include <loops/launch_geometry.hpp>

#include "../../hardware/caching_allocator/test_caching_allocator.hpp"

#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command_token.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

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
	cuda::launch_geometry geometry;
	cuda::flat_layout<3> layout;
	std::array<void*, 1> outputs;
	std::array<const void*, 2> inputs;
};

std::vector<recorded_launch>& get_launches()
{
	static std::vector<recorded_launch> launches;
	return launches;
}

/// A launcher that launches nothing and records its arguments.
void record_launch(
	cudaStream_t stream,
	const cuda::launch_geometry &geometry,
	const cuda::flat_layout<3> &layout,
	const std::array<void*, 1> &outputs,
	const std::array<const void*, 2> &inputs
)
{
	get_launches().push_back({ stream, geometry, layout, outputs, inputs });
}

/// Three operands of 4 byte elements over the same layout.
cuda::kernel_layout make_layout(const strided_layout &layout)
{
	joint_layout_builder builder;
	builder.add_operand(layout);
	builder.add_operand(layout);
	builder.add_operand(layout);
	const std::array<std::size_t, 3> element_sizes = { 4, 4, 4 };
	return cuda::kernel_layout(builder.build(), make_span(element_sizes));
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

/// The buffers of a program of one output and two inputs, and its launch.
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

	void launch(const cuda::stream_program &program) const
	{
		const std::array<std::shared_ptr<buffer>, 1> outputs = {
			m_operands[0]
		};
		const std::array<std::shared_ptr<const buffer>, 2> inputs = {
			m_operands[1], m_operands[2]
		};
		program.launch(
			make_span(outputs),
			make_span(inputs),
			span<const std::shared_ptr<buffer>>(),
			cuda::launch_context(cudaStreamPerThread, m_profile)
		);
	}

	const void* get_device_ptr(std::size_t operand) const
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
	"an elementwise_program should launch once over a layout a kernel "
	"walks whole",
	"[elementwise_program]"
)
{
	const program_fixture fixture;
	const std::array<std::size_t, 2> extents = { 3, 5 };
	const cuda::elementwise_program<1, 2> program(
		make_layout(strided_layout::make_contiguous_layout(make_span(extents))),
		&record_launch
	);

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 1 );
	CHECK( launches[0].stream == cudaStreamPerThread );
	CHECK( launches[0].geometry.grid_size == 1 );
	CHECK( launches[0].layout.get_rank() == 1 );
	CHECK( launches[0].layout.get_element_count() == 15 );
	CHECK( launches[0].layout.get_stride(2, 0) == 4 );
}

TEST_CASE(
	"an elementwise_program should give its launcher the device pointers "
	"of the outputs and of the inputs",
	"[elementwise_program]"
)
{
	const program_fixture fixture;
	const std::array<std::size_t, 1> extents = { 6 };
	const cuda::elementwise_program<1, 2> program(
		make_layout(strided_layout::make_contiguous_layout(make_span(extents))),
		&record_launch
	);

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 1 );
	CHECK( launches[0].outputs[0] == fixture.get_device_ptr(0) );
	CHECK( launches[0].inputs[0] == fixture.get_device_ptr(1) );
	CHECK( launches[0].inputs[1] == fixture.get_device_ptr(2) );
	CHECK( fixture.get_device_ptr(0) != fixture.get_device_ptr(1) );
	CHECK( fixture.get_device_ptr(1) != fixture.get_device_ptr(2) );
}

TEST_CASE(
	"an elementwise_program should launch once for each position of the "
	"axes beyond a kernel's",
	"[elementwise_program]"
)
{
	const program_fixture fixture;
	const auto rank = cuda::flat_layout<3>::max_rank + 2;
	const cuda::elementwise_program<1, 2> program(
		make_layout(make_alternating_layout(rank)),
		&record_launch
	);

	fixture.launch(program);

	const auto &launches = get_launches();
	REQUIRE( launches.size() == 4 );
	for (const auto &launch : launches)
	{
		CHECK( launch.layout.get_rank() == cuda::flat_layout<3>::max_rank );
		CHECK(
			launch.layout.get_element_count() ==
			std::uint64_t(1) << cuda::flat_layout<3>::max_rank
		);
		CHECK( launch.geometry.grid_size == launches[0].geometry.grid_size );
	}
	CHECK( launches[0].layout.get_offset(0) != launches[1].layout.get_offset(0) );
	CHECK( launches[1].layout.get_offset(0) != launches[2].layout.get_offset(0) );
	CHECK( launches[2].layout.get_offset(1) != launches[3].layout.get_offset(1) );
}

TEST_CASE(
	"an elementwise_program should launch nothing over a layout without "
	"elements",
	"[elementwise_program]"
)
{
	const program_fixture fixture;
	const std::array<std::size_t, 2> extents = { 0, 4 };
	const cuda::elementwise_program<1, 2> program(
		make_layout(strided_layout::make_contiguous_layout(make_span(extents))),
		&record_launch
	);

	fixture.launch(program);

	CHECK( get_launches().empty() );
}

TEST_CASE(
	"an elementwise_program should launch a launcher that carries what "
	"its kernel takes",
	"[elementwise_program]"
)
{
	const program_fixture fixture;
	const std::array<std::size_t, 1> extents = { 6 };
	std::vector<int> carried;
	const int value = 42;
	const cuda::elementwise_program<1, 2> program(
		make_layout(strided_layout::make_contiguous_layout(make_span(extents))),
		[&carried, value] (
			cudaStream_t /*stream*/,
			const cuda::launch_geometry& /*geometry*/,
			const cuda::flat_layout<3>& /*layout*/,
			const std::array<void*, 1>& /*outputs*/,
			const std::array<const void*, 2>& /*inputs*/
		)
		{
			carried.push_back(value);
		}
	);

	fixture.launch(program);

	CHECK( carried == std::vector<int>{ 42 } );
}

TEST_CASE(
	"an elementwise_program should give its launcher the layout of the "
	"indices after that of the operands",
	"[elementwise_program]"
)
{
	const program_fixture fixture;
	const std::array<std::size_t, 1> extents = { 6 };
	const std::array<std::ptrdiff_t, 1> strides = { 1 };
	joint_layout_builder builder;
	builder.add_operand(make_span(extents), make_span(strides), 0);
	builder.add_operand(make_span(extents), make_span(strides), 0);
	builder.add_operand(make_span(extents), make_span(strides), 0);
	const std::array<std::size_t, 3> element_sizes = { 8, 8, 1 };
	std::vector<cuda::flat_layout<3>> layouts;
	const cuda::elementwise_program<1, 1, 1> program(
		cuda::kernel_layout(builder.build(), make_span(element_sizes)),
		[&layouts] (
			cudaStream_t /*stream*/,
			const cuda::launch_geometry& /*geometry*/,
			const cuda::flat_layout<3> &layout,
			const std::array<void*, 1>& /*outputs*/,
			const std::array<const void*, 1>& /*inputs*/
		)
		{
			layouts.push_back(layout);
		}
	);

	fixture.launch(program);

	REQUIRE( layouts.size() == 1 );
	CHECK( layouts[0].get_stride(1, 0) == 8 );
	CHECK( layouts[0].get_stride(2, 0) == 1 );
	CHECK( layouts[0].get_offset(2) == 0 );
}
