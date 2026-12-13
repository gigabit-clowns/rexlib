// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/roll/roll_program_builder.hpp>

#include <hardware/device_memory_resource.hpp>
#include <loops/flat_layout.hpp>
#include <loops/kernel_layout.hpp>
#include <skeletons/roll/roll_program.hpp>

#include "../../hardware/mock/mock_command_queue.hpp"

#include <rexlib/backends/portable/programs/fourier/fftshift_shift.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/fourier/fftshift_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;

namespace
{

using test_builder = cuda::roll_program_builder<
	ops::fftshift_operation,
	portable::fftshift_shift_policy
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

/// An fftshift of some axes of an array.
struct shift_of
{
	shift_of(
		const std::vector<std::size_t> &extents,
		ops::axis_list axes,
		numerical_type type = numerical_type::float32
	)
		: memory(0)
		, operation(ops::axis_selection(std::move(axes)))
		, outputs({{ make_operand(extents, type, memory) }})
		, inputs({{ make_operand(extents, type, memory) }})
	{
	}

	cuda::device_memory_resource memory;
	ops::fftshift_operation operation;
	std::array<operand_descriptor, 1> outputs;
	std::array<operand_descriptor, 1> inputs;
};

std::vector<cuda::kernel_layout> plan_of(const shift_of &shift)
{
	const test_builder builder;
	return builder.make_plan(
		shift.operation,
		make_span(shift.outputs),
		make_span(shift.inputs)
	);
}

} // anonymous namespace

TEST_CASE(
	"a roll_program_builder should build the programs of its operation",
	"[roll_program_builder]"
)
{
	const test_builder builder;

	CHECK(
		builder.get_operation_id() ==
			operation_id::of<ops::fftshift_operation>()
	);
}

TEST_CASE(
	"a roll_program_builder should plan a block for every choice of run "
	"along every shifted axis, in bytes",
	"[roll_program_builder]"
)
{
	// fftshift of a 4 x 6 array along both axes: shifts of 2 and 3.
	const shift_of shift({ 4, 6 }, ops::axis_list{ 0, 1 });
	const auto blocks = plan_of(shift);

	REQUIRE( blocks.size() == 4 );
	std::uint64_t total = 0;
	for (const auto &block : blocks)
	{
		CHECK( block.get_number_of_operands() == 2 );
		CHECK( block.get_element_count() == 6 );
		total += block.get_element_count();
	}
	CHECK( total == 24 );

	// The block of the runs that do not wrap: rows [2, 4) and columns
	// [3, 6) of the output, from rows [0, 2) and columns [0, 3) of the
	// input, each row of 4-byte elements 24 bytes from the next.
	const auto flat = blocks[0].make_flat_layout<2>(0);
	REQUIRE( flat.get_rank() == 2 );
	CHECK( flat.get_extent(0) == 3 );
	CHECK( flat.get_extent(1) == 2 );
	CHECK( flat.get_stride(0, 0) == 4 );
	CHECK( flat.get_stride(0, 1) == 24 );
	CHECK( flat.get_offset(0) == (2 * 6 + 3) * 4 );
	CHECK( flat.get_offset(1) == 0 );
}

TEST_CASE(
	"a roll_program_builder should not shift an axis of one element",
	"[roll_program_builder]"
)
{
	const shift_of shift({ 1, 6 }, ops::axis_list{ 0, 1 });
	const auto blocks = plan_of(shift);

	REQUIRE( blocks.size() == 2 );
	CHECK( blocks[0].get_element_count() == 3 );
	CHECK( blocks[1].get_element_count() == 3 );
}

TEST_CASE(
	"a roll_program_builder should plan nothing to launch for an array "
	"without elements",
	"[roll_program_builder]"
)
{
	const shift_of shift({ 0, 6 }, ops::axis_list{ 0, 1 });
	for (const auto &block : plan_of(shift))
	{
		CHECK( block.get_launch_count() == 0 );
	}
}

TEST_CASE(
	"a roll_program_builder should build a roll program for every element "
	"type",
	"[roll_program_builder]"
)
{
	const test_builder builder;
	cuda::mock_command_queue queue;

	for (std::size_t type = 0;
		type < static_cast<std::size_t>(numerical_type::count);
		++type)
	{
		const shift_of shift(
			{ 4, 5 },
			ops::axis_list{ 0, 1 },
			static_cast<numerical_type>(type)
		);
		const auto result = builder.build(
			shift.operation,
			make_span(shift.outputs),
			make_span(shift.inputs),
			queue,
			nullptr
		);
		REQUIRE( result != nullptr );
		CHECK(
			dynamic_cast<const cuda::roll_program*>(result.get()) != nullptr
		);
	}
}
