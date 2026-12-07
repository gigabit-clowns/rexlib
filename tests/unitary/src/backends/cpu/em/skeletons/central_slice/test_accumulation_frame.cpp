// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/accumulation_frame.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/broadcast_error.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

operand_descriptor make_descriptor(std::vector<std::size_t> extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

const std::array<std::size_t, 3> frame_core_ranks = {{ 1, 0, 2 }};

} // anonymous namespace

TEST_CASE(
	"make_accumulation_frame should hold the inputs and then the outputs",
	"[accumulation_frame]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 4, 1, 5 }), make_descriptor({ 4, 1 })
	};
	const std::array<operand_descriptor, 3> inputs = {
		make_descriptor({ 4, 1, 5 }),
		make_descriptor({ 4, 1 }),
		make_descriptor({ 3, 6, 7 })
	};

	const auto frame = make_accumulation_frame(
		make_span(outputs), make_span(inputs), make_span(frame_core_ranks)
	);

	REQUIRE( frame.get_operand_count() == 5 );
	REQUIRE( frame.get_rank() == 2 );
	CHECK( frame.get_extent(0) == 4 );
	CHECK( frame.get_extent(1) == 3 );
	CHECK( frame.get_operand(2).get_core().get_rank() == 2 );
	CHECK( frame.get_operand(2).get_core().get_extent(0) == 6 );
	CHECK( frame.get_operand(2).spans(1) );
	CHECK_FALSE( frame.get_operand(2).spans(0) );
	CHECK( frame.get_operand(3).spans(0) );
	CHECK_FALSE( frame.get_operand(3).spans(1) );
}

TEST_CASE(
	"make_accumulation_frame should give an output the core rank of its "
	"accumulator",
	"[accumulation_frame]"
)
{
	const std::array<operand_descriptor, 2> outputs = {
		make_descriptor({ 4, 5 }), make_descriptor({ 4 })
	};
	const std::array<operand_descriptor, 3> inputs = {
		make_descriptor({ 5 }),
		make_descriptor({}),
		make_descriptor({ 6, 7 })
	};

	const auto frame = make_accumulation_frame(
		make_span(outputs), make_span(inputs), make_span(frame_core_ranks)
	);

	REQUIRE( frame.get_rank() == 1 );
	CHECK( frame.get_operand(3).get_core().get_rank() == 1 );
	CHECK( frame.get_operand(3).get_core().get_extent(0) == 5 );
	CHECK( frame.get_operand(4).get_core().get_rank() == 0 );
	CHECK( frame.get_operand(4).spans(0) );
}

TEST_CASE(
	"make_accumulation_frame should hold the inputs alone when there is no "
	"output",
	"[accumulation_frame]"
)
{
	const std::array<operand_descriptor, 3> inputs = {
		make_descriptor({ 2, 5 }),
		make_descriptor({ 2 }),
		make_descriptor({ 6, 7 })
	};

	const auto frame = make_accumulation_frame(
		span<const operand_descriptor>(),
		make_span(inputs),
		make_span(frame_core_ranks)
	);

	CHECK( frame.get_operand_count() == 3 );
	CHECK( frame.get_rank() == 1 );
}

TEST_CASE(
	"make_accumulation_frame should reject operands that the frame rejects",
	"[accumulation_frame]"
)
{
	const std::array<operand_descriptor, 3> inputs = {
		make_descriptor({ 2, 5 }),
		make_descriptor({ 2 }),
		make_descriptor({ 6, 7 })
	};

	SECTION( "an output with fewer axes than the core of its accumulator" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_descriptor({})
		};

		CHECK_THROWS_AS(
			make_accumulation_frame(
				make_span(outputs),
				make_span(inputs),
				make_span(frame_core_ranks)
			),
			std::invalid_argument
		);
	}

	SECTION( "an output whose batch axes do not broadcast with the inputs" )
	{
		const std::array<operand_descriptor, 1> outputs = {
			make_descriptor({ 3, 5 })
		};

		CHECK_THROWS_AS(
			make_accumulation_frame(
				make_span(outputs),
				make_span(inputs),
				make_span(frame_core_ranks)
			),
			broadcast_error
		);
	}
}
