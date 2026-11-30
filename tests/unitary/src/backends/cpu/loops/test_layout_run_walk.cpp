// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/layout_run_walk.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/span.hpp>

#include <trompeloeil.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

class mock_run_visitor
{
public:
	MAKE_CONST_MOCK3(
		visit,
		void(std::size_t position, std::size_t count, std::ptrdiff_t offset)
	);
};

// A visitor for the walks that hands each run to the mock, with the offset
// the cursor places the operand at.
auto forward_to(const mock_run_visitor &visitor, const joint_cursor &cursor)
{
	return [&visitor, &cursor] (std::size_t position, std::size_t count)
	{
		visitor.visit(position, count, cursor.get_offsets()[0]);
	};
}

// A layout of one operand whose axes are kept as given, the first one
// being the innermost.
joint_layout make_layout(
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &strides
)
{
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	builder.add_operand(make_span(extents), make_span(strides), 0);
	return builder.build({});
}

} // anonymous namespace

TEST_CASE(
	"walk_layout_runs should visit the runs of a layout in order",
	"[layout_run_walk]"
)
{
	const auto layout = make_layout({3, 4}, {1, 100});
	joint_cursor cursor;
	const mock_run_visitor visitor;
	trompeloeil::sequence sequence;
	REQUIRE_CALL(visitor, visit(0U, 3U, 0)).IN_SEQUENCE(sequence);
	REQUIRE_CALL(visitor, visit(3U, 3U, 100)).IN_SEQUENCE(sequence);
	REQUIRE_CALL(visitor, visit(6U, 3U, 200)).IN_SEQUENCE(sequence);
	REQUIRE_CALL(visitor, visit(9U, 3U, 300)).IN_SEQUENCE(sequence);

	walk_layout_runs(layout, cursor, 0, 12, forward_to(visitor, cursor));
}

TEST_CASE(
	"walk_layout_runs should cut the runs at the ends of its range",
	"[layout_run_walk]"
)
{
	const auto layout = make_layout({3, 4}, {1, 100});
	joint_cursor cursor;
	const mock_run_visitor visitor;
	trompeloeil::sequence sequence;
	REQUIRE_CALL(visitor, visit(4U, 2U, 101)).IN_SEQUENCE(sequence);
	REQUIRE_CALL(visitor, visit(6U, 3U, 200)).IN_SEQUENCE(sequence);
	REQUIRE_CALL(visitor, visit(9U, 1U, 300)).IN_SEQUENCE(sequence);

	walk_layout_runs(layout, cursor, 4, 10, forward_to(visitor, cursor));
}

TEST_CASE(
	"walk_layout_runs should visit nothing for an empty range",
	"[layout_run_walk]"
)
{
	const auto layout = make_layout({3, 4}, {1, 100});
	joint_cursor cursor;
	const mock_run_visitor visitor;

	walk_layout_runs(layout, cursor, 5, 5, forward_to(visitor, cursor));
}

TEST_CASE(
	"walk_layout_runs should visit nothing for a layout without positions",
	"[layout_run_walk]"
)
{
	const auto layout = make_layout({0}, {1});
	joint_cursor cursor;
	const mock_run_visitor visitor;

	walk_layout_runs(layout, cursor, 0, 1, forward_to(visitor, cursor));
}

TEST_CASE(
	"walk_layout_runs should visit the one position of a layout without "
	"axes",
	"[layout_run_walk]"
)
{
	const auto layout = make_layout({}, {});
	joint_cursor cursor;
	const mock_run_visitor visitor;
	REQUIRE_CALL(visitor, visit(0U, 1U, 0));

	walk_layout_runs(layout, cursor, 0, 1, forward_to(visitor, cursor));
}

TEST_CASE(
	"walk_placed_layout_runs should count positions from where the cursor "
	"is placed",
	"[layout_run_walk]"
)
{
	const auto layout = make_layout({3, 4}, {1, 100});
	joint_cursor cursor;
	const auto run = layout.seek(cursor, 4);
	const mock_run_visitor visitor;
	trompeloeil::sequence sequence;
	REQUIRE_CALL(visitor, visit(0U, 2U, 101)).IN_SEQUENCE(sequence);
	REQUIRE_CALL(visitor, visit(2U, 3U, 200)).IN_SEQUENCE(sequence);
	REQUIRE_CALL(visitor, visit(5U, 1U, 300)).IN_SEQUENCE(sequence);

	walk_placed_layout_runs(
		layout, cursor, run, 6, forward_to(visitor, cursor)
	);
}
