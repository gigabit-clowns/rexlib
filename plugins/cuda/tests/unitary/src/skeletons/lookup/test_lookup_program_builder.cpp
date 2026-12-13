// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/lookup/lookup_program_builder.hpp>

#include <hardware/device_memory_resource.hpp>
#include <loops/element_index_tags.hpp>
#include <loops/flat_layout.hpp>
#include <loops/kernel_layout.hpp>
#include <skeletons/elementwise/elementwise_program.hpp>
#include <skeletons/lookup/lookup_core.hpp>
#include <skeletons/lookup/lookup_launcher.hpp>
#include <skeletons/lookup/lookup_plan.hpp>

#include "../../hardware/mock/mock_command_queue.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/indexing/take_along_axis_operation.hpp>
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
	const std::array<cuda::lookup_core, 2>& /*cores*/
)
{
}

/// The launchers of a take along an axis, for single precision only.
struct test_launchers
{
	using indexing_type = cuda::no_index_tag;
	using table_type = cuda::lookup_launch_table<1, 2>;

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

using test_builder = cuda::lookup_program_builder<
	ops::take_along_axis_operation,
	test_launchers
>;

/// A launcher of a kernel that is handed an index, which launches nothing.
void launch_nothing_indexed(
	cudaStream_t /*stream*/,
	const cuda::launch_geometry& /*geometry*/,
	const cuda::flat_layout<4>& /*layout*/,
	const std::array<void*, 1>& /*outputs*/,
	const std::array<const void*, 2>& /*inputs*/,
	const std::array<cuda::lookup_core, 2>& /*cores*/
)
{
}

/// The launchers of a take along an axis that are handed the position
/// along the core axes, for single precision only.
struct test_indexed_launchers
{
	using indexing_type = cuda::core_index_tag;
	using table_type = cuda::lookup_launch_table<1, 2, 1>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::float32)] =
				&launch_nothing_indexed;
			return result;
		}();

		return table;
	}
};

using test_indexed_builder = cuda::lookup_program_builder<
	ops::take_along_axis_operation,
	test_indexed_launchers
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

/// A take along the middle axis of 5 x 3 x 2 positions, from lines of 7.
struct middle_axis_take
{
	explicit middle_axis_take(numerical_type type = numerical_type::float32)
		: memory(0)
		, operation(ops::axis_selection(ops::axis_list{ 1 }))
		, outputs({{ make_operand({ 5, 3, 2 }, type, memory) }})
		, inputs({{
			make_operand({ 5, 7, 2 }, type, memory),
			make_operand({ 5, 3, 2 }, numerical_type::int64, memory),
		}})
	{
	}

	cuda::device_memory_resource memory;
	ops::take_along_axis_operation operation;
	std::array<operand_descriptor, 1> outputs;
	std::array<operand_descriptor, 2> inputs;
};

} // anonymous namespace

TEST_CASE(
	"a lookup_program_builder should build the programs of its operation",
	"[lookup_program_builder]"
)
{
	const test_builder builder;

	CHECK(
		builder.get_operation_id() ==
			operation_id::of<ops::take_along_axis_operation>()
	);
}

TEST_CASE(
	"a lookup_program_builder should hand the kernel the core of an input "
	"it looks up, in bytes",
	"[lookup_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_take take;

	const auto plan = builder.make_plan(
		take.operation,
		make_span(take.outputs),
		make_span(take.inputs)
	);

	const auto &line = plan.get_core(0);
	REQUIRE( line.get_rank() == 1 );
	CHECK( line.get_extent(0) == 7 );
	CHECK( line.get_stride(0) == 8 );
	CHECK( plan.get_core(1).get_rank() == 0 );
}

TEST_CASE(
	"a lookup_program_builder should walk the outputs in the order of their "
	"memory and leave an input it looks up at the start of its core",
	"[lookup_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_take take;

	const auto plan = builder.make_plan(
		take.operation,
		make_span(take.outputs),
		make_span(take.inputs)
	);
	const auto &layout = plan.get_layout();
	const auto flat = layout.make_flat_layout<3>(0);

	CHECK( layout.get_number_of_operands() == 3 );
	CHECK( layout.get_element_count() == 30 );
	// The value does not advance along the middle axis, so the axes stay
	// apart: innermost first, the last, the middle and the first.
	REQUIRE( flat.get_rank() == 3 );
	CHECK( flat.get_extent(0) == 2 );
	CHECK( flat.get_extent(1) == 3 );
	CHECK( flat.get_extent(2) == 5 );
	CHECK( flat.get_stride(0, 0) == 4 );
	CHECK( flat.get_stride(0, 1) == 8 );
	CHECK( flat.get_stride(0, 2) == 24 );
	CHECK( flat.get_stride(1, 0) == 4 );
	CHECK( flat.get_stride(1, 1) == 0 );
	CHECK( flat.get_stride(1, 2) == 56 );
	CHECK( flat.get_stride(2, 1) == 16 );
}

TEST_CASE(
	"a lookup_program_builder should add the counter of the position along "
	"the core axes when its kernels are handed it",
	"[lookup_program_builder]"
)
{
	const test_indexed_builder builder;
	const middle_axis_take take;

	const auto plan = builder.make_plan(
		take.operation,
		make_span(take.outputs),
		make_span(take.inputs)
	);
	const auto &layout = plan.get_layout();

	REQUIRE( layout.get_number_of_operands() == 4 );
	// Its offset at element (i, j, k) of the result is j, in bytes.
	for (std::size_t axis = 0; axis < layout.get_rank(); ++axis)
	{
		const auto result_stride = layout.get_stride(0, axis);
		const auto counter_stride = layout.get_stride(3, axis);
		CHECK( counter_stride == (result_stride == 8 ? 1 : 0) );
	}
}

TEST_CASE(
	"a lookup_program_builder should build an elementwise program that "
	"carries the cores in its launcher",
	"[lookup_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_take take;
	cuda::mock_command_queue queue;

	const auto result = builder.build(
		take.operation,
		make_span(take.outputs),
		make_span(take.inputs),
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
	"a lookup_program_builder should refuse element types it has no "
	"launcher for",
	"[lookup_program_builder]"
)
{
	const test_builder builder;
	const middle_axis_take take(numerical_type::int16);
	cuda::mock_command_queue queue;

	CHECK_THROWS_AS(
		builder.build(
			take.operation,
			make_span(take.outputs),
			make_span(take.inputs),
			queue,
			nullptr
		),
		std::logic_error
	);
}
