// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <core/layout/batch_prefix.hpp>

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"batch_prefix should keep the core and the offset of its operand",
	"[batch_prefix]"
)
{
	const batch_prefix prefix(
		operand_core(2, { 3, 4 }, { 4, 1 }),
		{ 2, 1 },
		{ 12, 0 },
		7
	);

	CHECK( prefix.get_core().get_rank() == 2 );
	CHECK( prefix.get_core().get_extent(1) == 4 );
	CHECK( prefix.get_offset() == 7 );
}

TEST_CASE(
	"batch_prefix should span the axes along which its operand has more "
	"than one position",
	"[batch_prefix]"
)
{
	const batch_prefix prefix(operand_core(), { 2, 1, 5 }, { 5, 0, 1 }, 0);

	CHECK( prefix.spans(0) );
	CHECK_FALSE( prefix.spans(1) );
	CHECK( prefix.spans(2) );
}

TEST_CASE(
	"batch_prefix should give the extent of its operand along each axis",
	"[batch_prefix]"
)
{
	const batch_prefix prefix(operand_core(), { 2, 1, 0 }, { 1, 0, 1 }, 0);

	CHECK( prefix.get_extent(0) == 2 );
	CHECK( prefix.get_extent(1) == 1 );
	CHECK( prefix.get_extent(2) == 0 );
	CHECK_FALSE( prefix.spans(2) );
}

TEST_CASE(
	"batch_prefix should step along the axes it spans with a stride that is "
	"not zero",
	"[batch_prefix]"
)
{
	const batch_prefix prefix(operand_core(), { 2, 1, 5 }, { 0, 3, -1 }, 4);

	CHECK_FALSE( prefix.steps(0) );
	CHECK_FALSE( prefix.steps(1) );
	CHECK( prefix.steps(2) );
}

TEST_CASE(
	"batch_prefix should select its strides in the order of the axes asked",
	"[batch_prefix]"
)
{
	const batch_prefix prefix(operand_core(), { 2, 3, 5 }, { 15, 5, 1 }, 0);
	const std::array<std::size_t, 2> axes = {{ 2, 0 }};
	const std::vector<std::size_t> none;

	CHECK(
		prefix.select_strides(make_span(axes)) ==
		std::vector<std::ptrdiff_t>{ 1, 15 }
	);
	CHECK( prefix.select_strides(make_span(none)).empty() );
}
