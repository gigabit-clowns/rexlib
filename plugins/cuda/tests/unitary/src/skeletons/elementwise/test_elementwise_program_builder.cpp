// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/elementwise/elementwise_program_builder.hpp>

#include <hardware/device_memory_resource.hpp>
#include <loops/flat_layout.hpp>
#include <loops/kernel_layout.hpp>
#include <skeletons/elementwise/elementwise_launcher.hpp>
#include <skeletons/elementwise/elementwise_program.hpp>

#include "../../hardware/mock/mock_command_queue.hpp"

#include <rexlib/core/backend_priority.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

/// A launcher that launches nothing.
void launch_nothing(
	cudaStream_t /*stream*/,
	const cuda::launch_geometry& /*geometry*/,
	const cuda::flat_layout<3>& /*layout*/,
	const std::array<void*, 1>& /*outputs*/,
	const std::array<const void*, 2>& /*inputs*/
)
{
}

/// The launchers of a program of one output and two inputs that has a
/// kernel for 32 bit integers and for single precision only.
struct test_launchers
{
	using table_type = cuda::elementwise_launch_table<1, 2>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::int32)] =
				&launch_nothing;
			result[static_cast<std::size_t>(numerical_type::float32)] =
				&launch_nothing;
			return result;
		}();

		return table;
	}
};

using test_builder =
	cuda::elementwise_program_builder<ops::add_operation, test_launchers>;

operand_descriptor make_operand(
	const std::vector<std::size_t> &extents,
	numerical_type type,
	const memory_resource &resource
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		type,
		&resource
	);
}

} // anonymous namespace

TEST_CASE(
	"an elementwise_program_builder should build the programs of its "
	"operation",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;

	CHECK(
		builder.get_operation_id() == operation_id::of<ops::add_operation>()
	);
}

TEST_CASE(
	"an elementwise_program_builder should merge the axes of operands "
	"that lie alike",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const cuda::device_memory_resource memory(0);
	const auto operand = make_operand({ 3, 5 }, numerical_type::int32, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	const auto layout = builder.make_plan(
		ops::add_operation(),
		make_span(outputs),
		make_span(inputs)
	);

	CHECK( layout.get_number_of_operands() == 3 );
	CHECK( layout.get_element_count() == 15 );
	CHECK( layout.get_kernel_rank() == 1 );
	CHECK( layout.get_launch_count() == 1 );
	CHECK( layout.is_dense(0, 4) );
	CHECK( layout.is_dense(2, 4) );
}

TEST_CASE(
	"an elementwise_program_builder should broadcast an input in the "
	"frame of the outputs",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const cuda::device_memory_resource memory(0);
	const std::array<operand_descriptor, 1> outputs = {
		make_operand({ 3, 5 }, numerical_type::float32, memory)
	};
	const std::array<operand_descriptor, 2> inputs = {
		make_operand({ 3, 5 }, numerical_type::float32, memory),
		make_operand({ 5 }, numerical_type::float32, memory),
	};

	const auto layout = builder.make_plan(
		ops::add_operation(),
		make_span(outputs),
		make_span(inputs)
	);
	const auto flat = layout.make_flat_layout<3>(0);

	// The inner axis walks the five elements of every operand, and the
	// outer one leaves the broadcast input where it is.
	REQUIRE( flat.get_rank() == 2 );
	CHECK( flat.get_extent(0) == 5 );
	CHECK( flat.get_extent(1) == 3 );
	CHECK( flat.get_stride(0, 0) == 4 );
	CHECK( flat.get_stride(2, 0) == 4 );
	CHECK( flat.get_stride(0, 1) == 20 );
	CHECK( flat.get_stride(1, 1) == 20 );
	CHECK( flat.get_stride(2, 1) == 0 );
}

TEST_CASE(
	"an elementwise_program_builder should take the sizes of the elements "
	"of each operand",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const cuda::device_memory_resource memory(0);
	const auto operand =
		make_operand({ 6 }, numerical_type::complex_float64, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	const auto layout = builder.make_plan(
		ops::add_operation(),
		make_span(outputs),
		make_span(inputs)
	);

	CHECK( layout.make_flat_layout<3>(0).get_stride(1, 0) == 16 );
}

TEST_CASE(
	"an elementwise_program_builder should build an elementwise program "
	"for the types its launchers have",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const ops::add_operation operation;
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const auto operand = make_operand({ 3, 5 }, numerical_type::int32, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	const auto result = builder.build(
		operation,
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);

	REQUIRE( result != nullptr );
	CHECK(
		dynamic_cast<const cuda::elementwise_program<1, 2>*>(result.get()) !=
		nullptr
	);
}

TEST_CASE(
	"an elementwise_program_builder should refuse to build for a type its "
	"launchers lack",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const ops::add_operation operation;
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const auto operand = make_operand({ 3, 5 }, numerical_type::int8, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	CHECK_THROWS_AS(
		builder.build(
			operation,
			make_span(outputs),
			make_span(inputs),
			queue,
			nullptr
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"an elementwise_program_builder should not be suitable for another "
	"backend's queue",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const ops::add_operation operation;
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const auto operand = make_operand({ 3, 5 }, numerical_type::int32, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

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
