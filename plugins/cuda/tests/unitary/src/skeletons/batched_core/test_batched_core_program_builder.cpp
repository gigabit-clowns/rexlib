// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/batched_core/batched_core_program_builder.hpp>

#include <hardware/device_memory_resource.hpp>
#include <loops/device_core.hpp>
#include <loops/flat_layout.hpp>
#include <loops/kernel_layout.hpp>
#include <skeletons/batched_core/batched_core_launcher.hpp>
#include <skeletons/batched_core/batched_core_plan.hpp>
#include <skeletons/elementwise/elementwise_program.hpp>

#include "../../hardware/mock/mock_command_queue.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/linalg/cross_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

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
	const std::array<const void*, 2>& /*inputs*/,
	const std::array<cuda::device_core, 1>& /*output_cores*/,
	const std::array<cuda::device_core, 2>& /*input_cores*/
)
{
}

/// The launchers of a cross product, for single precision only.
struct test_launchers
{
	using table_type = cuda::batched_core_launch_table<1, 2>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::float32)] =
				&launch_nothing;
			return result;
		}();

		return table;
	}
};

using test_builder = cuda::batched_core_program_builder<
	ops::cross_operation,
	test_launchers
>;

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

/// A cross product along the middle axis of 5 x 3 x 2 vectors, the right
/// one broadcast along the first axis.
struct middle_axis_cross
{
	explicit middle_axis_cross(numerical_type type = numerical_type::float32)
		: memory(0)
		, operation(ops::axis_selection(ops::axis_list{ 1 }))
		, outputs({{ make_operand({ 5, 3, 2 }, type, memory) }})
		, inputs({{
			make_operand({ 5, 3, 2 }, type, memory),
			make_operand({ 3, 2 }, type, memory),
		}})
	{
	}

	cuda::device_memory_resource memory;
	ops::cross_operation operation;
	std::array<operand_descriptor, 1> outputs;
	std::array<operand_descriptor, 2> inputs;
};

} // anonymous namespace

TEST_CASE(
	"a batched_core_program_builder should build the programs of its "
	"operation",
	"[batched_core_program_builder]"
)
{
	const test_builder builder;

	CHECK(
		builder.get_operation_id() ==
			operation_id::of<ops::cross_operation>()
	);
}

TEST_CASE(
	"a batched_core_program_builder should hand the kernel the core of "
	"every operand, in bytes",
	"[batched_core_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_cross cross;

	const auto plan = builder.make_plan(
		cross.operation,
		make_span(cross.outputs),
		make_span(cross.inputs)
	);

	const auto &result = plan.get_output_core(0);
	REQUIRE( result.get_rank() == 1 );
	CHECK( result.get_extent(0) == 3 );
	CHECK( result.get_stride(0) == 8 );
	for (std::size_t input = 0; input < 2; ++input)
	{
		INFO( input );
		const auto &core = plan.get_input_core(input);
		REQUIRE( core.get_rank() == 1 );
		CHECK( core.get_extent(0) == 3 );
		CHECK( core.get_stride(0) == 8 );
	}
}

TEST_CASE(
	"a batched_core_program_builder should walk the batch elements in the "
	"order of the memory of the outputs",
	"[batched_core_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_cross cross;

	const auto plan = builder.make_plan(
		cross.operation,
		make_span(cross.outputs),
		make_span(cross.inputs)
	);
	const auto &layout = plan.get_layout();
	const auto flat = layout.make_flat_layout<3>(0);

	CHECK( layout.get_number_of_operands() == 3 );
	CHECK( layout.get_element_count() == 10 );
	// The core axis is not walked, so the batch axes stay apart: innermost
	// first, the last and the first, along which the right vector is
	// broadcast.
	REQUIRE( flat.get_rank() == 2 );
	CHECK( flat.get_extent(0) == 2 );
	CHECK( flat.get_extent(1) == 5 );
	CHECK( flat.get_stride(0, 0) == 4 );
	CHECK( flat.get_stride(0, 1) == 24 );
	CHECK( flat.get_stride(1, 0) == 4 );
	CHECK( flat.get_stride(1, 1) == 24 );
	CHECK( flat.get_stride(2, 0) == 4 );
	CHECK( flat.get_stride(2, 1) == 0 );
}

TEST_CASE(
	"a batched_core_program_builder should give the core in bytes of the "
	"element type",
	"[batched_core_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_cross cross(numerical_type::complex_float64);

	const auto plan = builder.make_plan(
		cross.operation,
		make_span(cross.outputs),
		make_span(cross.inputs)
	);

	CHECK( plan.get_output_core(0).get_stride(0) == 32 );
	CHECK( plan.get_input_core(1).get_stride(0) == 32 );
	CHECK( plan.get_layout().make_flat_layout<3>(0).get_stride(0, 1) == 96 );
}

TEST_CASE(
	"a batched_core_program_builder should build an elementwise program over "
	"the batch elements that carries the cores in its launcher",
	"[batched_core_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_cross cross;
	cuda::mock_command_queue queue;

	const auto result = builder.build(
		cross.operation,
		make_span(cross.outputs),
		make_span(cross.inputs),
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
	"a batched_core_program_builder should refuse element types it has no "
	"launcher for",
	"[batched_core_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_cross cross(numerical_type::int16);
	cuda::mock_command_queue queue;

	CHECK_THROWS_AS(
		builder.build(
			cross.operation,
			make_span(cross.outputs),
			make_span(cross.inputs),
			queue,
			nullptr
		),
		std::logic_error
	);
}
