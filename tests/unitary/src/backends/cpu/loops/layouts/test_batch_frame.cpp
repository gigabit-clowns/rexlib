// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/layouts/batch_frame.hpp>

#include <rexlib/core/layout/broadcast_error.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

strided_layout make_layout(const std::vector<std::size_t> &extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

strided_layout make_layout(
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &strides,
	std::ptrdiff_t offset
)
{
	return strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		offset
	);
}

/**
 * @brief Two volumes, three images for both and a transform per volume and
 * image.
 */
batch_frame make_frame()
{
	const std::array<strided_layout, 3> layouts = {
		make_layout({ 2, 1, 8, 8, 5 }),
		make_layout({ 3, 4, 3 }),
		make_layout({ 2, 3, 3, 4 }, { 36, 12, 4, 1 }, 5)
	};
	const std::array<std::size_t, 3> core_ranks = {{ 3, 2, 2 }};
	return batch_frame(make_span(layouts), make_span(core_ranks));
}

} // anonymous namespace

TEST_CASE(
	"batch_frame should broadcast the axes the operands have before their "
	"cores",
	"[batch_frame]"
)
{
	const auto frame = make_frame();

	CHECK( frame.get_rank() == 2 );
	CHECK( frame.get_extent(0) == 2 );
	CHECK( frame.get_extent(1) == 3 );
	CHECK( frame.get_operand_count() == 3 );
}

TEST_CASE(
	"batch_frame should peel the trailing core off every operand",
	"[batch_frame]"
)
{
	const auto frame = make_frame();

	CHECK( frame.get_operand(0).get_core().get_rank() == 3 );
	CHECK( frame.get_operand(0).get_core().get_stride(0) == 40 );
	CHECK( frame.get_operand(1).get_core().get_rank() == 2 );
	CHECK( frame.get_operand(1).get_core().get_extent(1) == 3 );
	CHECK( frame.get_operand(2).get_core().get_stride(0) == 4 );
}

TEST_CASE(
	"batch_frame should have no axes when no operand has any before its "
	"core",
	"[batch_frame]"
)
{
	const std::array<strided_layout, 2> layouts = {
		make_layout({ 8, 8, 5 }), make_layout({})
	};
	const std::array<std::size_t, 2> core_ranks = {{ 3, 0 }};

	const batch_frame frame(make_span(layouts), make_span(core_ranks));

	CHECK( frame.get_rank() == 0 );
	CHECK( frame.get_operand(1).get_core().get_rank() == 0 );
}

TEST_CASE(
	"batch_frame should align every operand to its axes",
	"[batch_frame]"
)
{
	const auto frame = make_frame();

	CHECK( frame.get_operand(0).spans(0) );
	CHECK_FALSE( frame.get_operand(0).spans(1) );
	CHECK_FALSE( frame.get_operand(1).spans(0) );
	CHECK( frame.get_operand(1).spans(1) );
	CHECK( frame.get_operand(2).spans(0) );
	CHECK( frame.get_operand(2).spans(1) );
	CHECK( frame.get_operand(2).get_offset() == 5 );
}

TEST_CASE(
	"batch_frame should tell an operand that repeats one element along an "
	"axis from one that lacks the axis",
	"[batch_frame]"
)
{
	const std::array<strided_layout, 2> layouts = {
		make_layout({ 4, 5 }, { 0, 1 }, 0), make_layout({ 4, 1, 5 })
	};
	const std::array<std::size_t, 2> core_ranks = {{ 1, 1 }};

	const batch_frame frame(make_span(layouts), make_span(core_ranks));

	REQUIRE( frame.get_rank() == 2 );
	CHECK_FALSE( frame.get_operand(0).spans(0) );
	CHECK( frame.get_operand(0).spans(1) );
	CHECK_FALSE( frame.get_operand(0).steps(1) );
	CHECK( frame.get_operand(1).steps(0) );
	CHECK_FALSE( frame.get_operand(1).spans(1) );
}

TEST_CASE(
	"batch_frame should select its extents in the order of the axes asked",
	"[batch_frame]"
)
{
	const auto frame = make_frame();
	const std::array<std::size_t, 2> axes = {{ 1, 0 }};

	CHECK(
		frame.select_extents(make_span(axes)) ==
		std::vector<std::size_t>{ 3, 2 }
	);
}

TEST_CASE(
	"batch_frame should lay an operand out over some of its axes, placed at "
	"its offset or displacing a placed pointer",
	"[batch_frame]"
)
{
	const auto frame = make_frame();
	const std::array<std::size_t, 1> axes = {{ 1 }};
	const auto extents = frame.select_extents(make_span(axes));

	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	frame.add_operand(builder, 0, make_span(axes));
	frame.add_operand(builder, 2, make_span(axes));
	frame.add_displacement(builder, 2, make_span(axes));
	const auto layout = builder.build();

	REQUIRE( layout.get_rank() == 1 );
	REQUIRE( layout.get_number_of_operands() == 3 );
	CHECK( layout.get_extents()[0] == 3 );
	CHECK( layout.get_strides(0)[0] == 0 );
	CHECK( layout.get_strides(1)[0] == 12 );
	CHECK( layout.get_offset(1) == 5 );
	CHECK( layout.get_strides(2)[0] == 12 );
	CHECK( layout.get_offset(2) == 0 );
}

TEST_CASE(
	"batch_frame should reject an operand with fewer axes than its core",
	"[batch_frame]"
)
{
	const std::array<strided_layout, 1> layouts = { make_layout({ 8, 5 }) };
	const std::array<std::size_t, 1> core_ranks = {{ 3 }};

	CHECK_THROWS_AS(
		batch_frame(make_span(layouts), make_span(core_ranks)),
		std::invalid_argument
	);
}

TEST_CASE(
	"batch_frame should reject operands whose axes before the cores do not "
	"broadcast together",
	"[batch_frame]"
)
{
	const std::array<strided_layout, 2> layouts = {
		make_layout({ 2, 5 }), make_layout({ 3, 5 })
	};
	const std::array<std::size_t, 2> core_ranks = {{ 1, 1 }};

	CHECK_THROWS_AS(
		batch_frame(make_span(layouts), make_span(core_ranks)),
		broadcast_error
	);
}
