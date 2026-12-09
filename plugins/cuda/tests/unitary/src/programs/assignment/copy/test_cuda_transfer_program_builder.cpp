// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <programs/assignment/copy/cuda_transfer_program_builder.hpp>
#include <dispatch/memory_reach.hpp>
#include <hardware/cuda_command_queue.hpp>
#include <hardware/device_memory_resource.hpp>
#include <hardware/pinned_memory_resource.hpp>
#include <hardware/pooled_event_recorder.hpp>

#include "../../../hardware/caching_allocator/mock/mock_memory_resource.hpp"
#include "../../../hardware/mock/mock_command_queue.hpp"
#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include <array>
#include <cstddef>
#include <memory>

using namespace rexlib;

namespace
{

/// The base, with what it leaves to the builders deriving from it stubbed.
class test_program_builder final
	: public cuda::cuda_transfer_program_builder
{
public:
	operation_id get_operation_id() const noexcept override
	{
		return operation_id::of<ops::copy_operation>();
	}

	std::shared_ptr<program> build(
		const operation& /*operation*/,
		span<const operand_descriptor> /*output_descriptors*/,
		span<const operand_descriptor> /*input_descriptors*/,
		command_queue& /*queue*/,
		program_cache* /*cache*/
	) const override
	{
		return nullptr;
	}
};

operand_descriptor make_operand(const memory_resource *resource)
{
	const std::array<std::size_t, 1> extents = { 6 };
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::int32,
		resource
	);
}

} // anonymous namespace

TEST_CASE(
	"a cuda_transfer_program_builder should not be suitable for another "
	"backend's queue",
	"[cuda_transfer_program_builder]"
)
{
	const test_program_builder builder;
	const ops::copy_operation operation;
	const cuda::device_memory_resource memory(0);
	const std::array<operand_descriptor, 1> outputs = { make_operand(&memory) };
	const std::array<operand_descriptor, 1> inputs = { make_operand(&memory) };
	cuda::mock_command_queue queue;

	CHECK(
		builder.get_suitability(
			operation,
			make_span(outputs),
			make_span(inputs),
			queue
		) ==
		backend_priority::unsupported
	);
}

TEST_CASE(
	"a cuda_transfer_program_builder should also be suitable for memory only "
	"the host reaches",
	"[cuda_transfer_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const test_program_builder builder;
	const ops::copy_operation operation;
	cuda::cuda_command_queue queue(
		0,
		std::make_shared<cuda::pooled_event_recorder>(0),
		cuda::make_test_device_profile()
	);

	const cuda::device_memory_resource own(0);
	const cuda::device_memory_resource other(1);
	cuda::mock_memory_resource pageable;
	ALLOW_CALL(pageable, get_kind())
		.RETURN(memory_resource_kind::host);

	// It stages through page locked memory, which the device has to reach.
	REQUIRE(
		cuda::reach_pinned_memory(
			cuda::pinned_memory_resource::get().get_kind()
		) != cuda::memory_reach::host_only
	);

	SECTION( "to the device from pageable memory" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_operand(&own)
		};
		const std::array<operand_descriptor, 1> inputs = {
			make_operand(&pageable)
		};

		CHECK(
			builder.get_suitability(
				operation,
				make_span(outputs),
				make_span(inputs),
				queue
			) ==
			backend_priority::normal
		);
	}

	SECTION( "between pageable memory" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_operand(&pageable)
		};
		const std::array<operand_descriptor, 1> inputs = {
			make_operand(&pageable)
		};

		CHECK(
			builder.get_suitability(
				operation,
				make_span(outputs),
				make_span(inputs),
				queue
			) ==
			backend_priority::normal
		);
	}

	SECTION( "from another device" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_operand(&own)
		};
		const std::array<operand_descriptor, 1> inputs = {
			make_operand(&other)
		};

		CHECK(
			builder.get_suitability(
				operation,
				make_span(outputs),
				make_span(inputs),
				queue
			) ==
			backend_priority::unsupported
		);
	}
}
