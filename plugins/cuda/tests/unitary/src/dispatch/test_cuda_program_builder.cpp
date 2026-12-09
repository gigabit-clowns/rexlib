// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <dispatch/cuda_program_builder.hpp>
#include <hardware/cuda_command_queue.hpp>
#include <hardware/device_memory_resource.hpp>
#include <hardware/pinned_memory_resource.hpp>
#include <hardware/pooled_event_recorder.hpp>

#include "../hardware/caching_allocator/mock/mock_memory_resource.hpp"
#include "../hardware/mock/mock_command_queue.hpp"
#include "../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/ops/assignment/fill_operation.hpp>

#include <array>
#include <cstddef>
#include <memory>

using namespace rexlib;

namespace
{

/// The base, with what it leaves to the builders deriving from it stubbed.
class test_program_builder final
	: public cuda::cuda_program_builder
{
public:
	operation_id get_operation_id() const noexcept override
	{
		return operation_id::of<ops::fill_operation>();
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
	const std::array<std::size_t, 2> extents = { 2, 3 };
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		resource
	);
}

} // anonymous namespace

TEST_CASE(
	"a cuda_program_builder should not be suitable for another backend's queue",
	"[cuda_program_builder]"
)
{
	const test_program_builder builder;
	const ops::fill_operation operation(scalar_value(1));
	const cuda::device_memory_resource memory(0);
	const std::array<operand_descriptor, 1> outputs = { make_operand(&memory) };
	cuda::mock_command_queue queue;

	CHECK(
		builder.get_suitability(
			operation,
			make_span(outputs),
			{},
			queue
		) ==
		backend_priority::unsupported
	);
}

TEST_CASE(
	"a cuda_program_builder should be suitable where its device reaches every "
	"operand",
	"[cuda_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const test_program_builder builder;
	const ops::fill_operation operation(scalar_value(1));
	cuda::cuda_command_queue queue(
		0,
		std::make_shared<cuda::pooled_event_recorder>(0),
		cuda::make_test_device_profile()
	);

	const cuda::device_memory_resource own(0);
	const cuda::device_memory_resource other(1);
	const auto &pinned = cuda::pinned_memory_resource::get();
	cuda::mock_memory_resource pageable;
	ALLOW_CALL(pageable, get_kind())
		.RETURN(memory_resource_kind::host);

	SECTION( "its own memory" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_operand(&own)
		};
		const std::array<operand_descriptor, 1> inputs = {
			make_operand(&own)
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

	SECTION( "page locked memory" )
	{
		// Every device this backend supports has unified addressing, so it
		// reaches page locked memory across the bus at least.
		const std::array<operand_descriptor, 1> outputs = {
			make_operand(&pinned)
		};

		CHECK(
			builder.get_suitability(
				operation,
				make_span(outputs),
				{},
				queue
			) ==
			backend_priority::normal
		);
	}

	SECTION( "another device's memory as an output" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_operand(&other)
		};

		CHECK(
			builder.get_suitability(
				operation,
				make_span(outputs),
				{},
				queue
			) ==
			backend_priority::unsupported
		);
	}

	SECTION( "pageable memory as an input" )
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
			backend_priority::unsupported
		);
	}

	SECTION( "an operand without memory" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_operand(nullptr)
		};

		CHECK(
			builder.get_suitability(
				operation,
				make_span(outputs),
				{},
				queue
			) ==
			backend_priority::unsupported
		);
	}
}
