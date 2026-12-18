// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"operand_core default constructs as an empty core",
	"[operand_core]"
)
{
	const operand_core core;

	CHECK( core.get_rank() == 0 );
	CHECK( core.get_extent(0) == 0 );
	CHECK( core.get_extent(1) == 0 );
	CHECK( core.get_stride(0) == 0 );
	CHECK( core.get_stride(1) == 0 );
}

TEST_CASE(
	"operand_core stores a rank two core as given",
	"[operand_core]"
)
{
	const operand_core core(2, { 3, 4 }, { 4, 1 });

	CHECK( core.get_rank() == 2 );
	CHECK( core.get_extent(0) == 3 );
	CHECK( core.get_extent(1) == 4 );
	CHECK( core.get_stride(0) == 4 );
	CHECK( core.get_stride(1) == 1 );
}

TEST_CASE(
	"operand_core stores a rank one core as given",
	"[operand_core]"
)
{
	const operand_core core(1, { 5, 0 }, { 2, 0 });

	CHECK( core.get_rank() == 1 );
	CHECK( core.get_extent(0) == 5 );
	CHECK( core.get_stride(0) == 2 );
}

TEST_CASE(
	"operand_core stores a rank three core as given",
	"[operand_core]"
)
{
	const operand_core core(3, { 8, 8, 5 }, { 40, 5, 1 });

	CHECK( core.get_rank() == 3 );
	CHECK( core.get_extent(2) == 5 );
	CHECK( core.get_stride(0) == 40 );
	CHECK( core.get_stride(2) == 1 );
}

TEST_CASE(
	"operand_core gives the extents and strides of its axes as spans",
	"[operand_core]"
)
{
	const operand_core core(2, { 3, 4 }, { -4, 1 });

	const auto extents = core.get_extents();
	const auto strides = core.get_strides();

	REQUIRE( extents.size() == 2 );
	CHECK( extents[0] == 3 );
	CHECK( extents[1] == 4 );
	REQUIRE( strides.size() == 2 );
	CHECK( strides[0] == -4 );
	CHECK( strides[1] == 1 );
}

TEST_CASE(
	"operand_core gives all the axes of a rank three core",
	"[operand_core]"
)
{
	const operand_core core(3, { 8, 8, 5 }, { 40, 5, 1 });

	const auto extents = core.get_extents();
	const auto strides = core.get_strides();

	REQUIRE( extents.size() == 3 );
	CHECK( extents[2] == 5 );
	REQUIRE( strides.size() == 3 );
	CHECK( strides[0] == 40 );
	CHECK( strides[2] == 1 );
}

TEST_CASE(
	"operand_core gives no extents and no strides for an empty core",
	"[operand_core]"
)
{
	const operand_core core;

	CHECK( core.get_extents().empty() );
	CHECK( core.get_strides().empty() );
}

TEST_CASE(
	"operand_core gives spans that make an equal core",
	"[operand_core]"
)
{
	const operand_core core(2, { 8, 5 }, { -10, 2 });

	const auto copy = make_operand_core(
		core.get_extents(),
		core.get_strides()
	);

	CHECK( copy.get_rank() == 2 );
	CHECK( copy.get_extent(0) == 8 );
	CHECK( copy.get_extent(1) == 5 );
	CHECK( copy.get_stride(0) == -10 );
	CHECK( copy.get_stride(1) == 2 );
}

TEST_CASE(
	"append_operand_core appends the axes of a core after those of others",
	"[operand_core]"
)
{
	std::vector<std::vector<std::size_t>> extents = { { 7 } };
	std::vector<std::vector<std::ptrdiff_t>> strides = { { 3 } };

	append_operand_core(
		operand_core(2, { 8, 5 }, { -10, 2 }),
		extents,
		strides
	);
	append_operand_core(operand_core(), extents, strides);

	REQUIRE( extents.size() == 3 );
	REQUIRE( strides.size() == 3 );
	CHECK( extents[0] == std::vector<std::size_t>{ 7 } );
	CHECK( strides[0] == std::vector<std::ptrdiff_t>{ 3 } );
	CHECK( extents[1] == std::vector<std::size_t>{ 8, 5 } );
	CHECK( strides[1] == std::vector<std::ptrdiff_t>{ -10, 2 } );
	CHECK( extents[2].empty() );
	CHECK( strides[2].empty() );
}

TEST_CASE(
	"make_operand_core makes a core of the extents and strides of its axes",
	"[operand_core]"
)
{
	const std::vector<std::size_t> extents = { 8, 5 };
	const std::vector<std::ptrdiff_t> strides = { -10, 2 };

	const auto core = make_operand_core(
		rexlib::make_span(extents),
		rexlib::make_span(strides)
	);

	CHECK( core.get_rank() == 2 );
	CHECK( core.get_extent(0) == 8 );
	CHECK( core.get_extent(1) == 5 );
	CHECK( core.get_stride(0) == -10 );
	CHECK( core.get_stride(1) == 2 );
}

TEST_CASE(
	"make_operand_core makes a core without axes of no extent",
	"[operand_core]"
)
{
	const auto core = make_operand_core(
		rexlib::span<const std::size_t>(),
		rexlib::span<const std::ptrdiff_t>()
	);

	CHECK( core.get_rank() == 0 );
}

TEST_CASE(
	"split_trailing_core peels the trailing axes off and keeps the rest as "
	"the batch",
	"[operand_core]"
)
{
	const std::vector<std::size_t> extents = { 2, 8, 8, 5 };
	const auto layout =
		rexlib::strided_layout::make_contiguous_layout(
			rexlib::make_span(extents)
		);
	std::vector<std::size_t> batch_extents;
	std::vector<std::ptrdiff_t> batch_strides;

	const auto core =
		split_trailing_core(layout, 3, batch_extents, batch_strides);

	CHECK( core.get_rank() == 3 );
	CHECK( core.get_extent(0) == 8 );
	CHECK( core.get_extent(1) == 8 );
	CHECK( core.get_extent(2) == 5 );
	CHECK( core.get_stride(0) == 40 );
	CHECK( core.get_stride(1) == 5 );
	CHECK( core.get_stride(2) == 1 );
	CHECK( batch_extents == std::vector<std::size_t>{ 2 } );
	CHECK( batch_strides == std::vector<std::ptrdiff_t>{ 320 } );
}

TEST_CASE(
	"split_trailing_core rejects a layout with fewer axes than the core",
	"[operand_core]"
)
{
	const std::vector<std::size_t> extents = { 8, 5 };
	const auto layout =
		rexlib::strided_layout::make_contiguous_layout(
			rexlib::make_span(extents)
		);
	std::vector<std::size_t> batch_extents;
	std::vector<std::ptrdiff_t> batch_strides;

	CHECK_THROWS_AS(
		split_trailing_core(layout, 3, batch_extents, batch_strides),
		std::invalid_argument
	);
}

TEST_CASE(
	"pad_as_column should read a vector core as a matrix of one column",
	"[operand_core]"
)
{
	const operand_core vector_core(1, {{ 5, 0 }}, {{ 2, 0 }});

	const auto padded = pad_as_column(vector_core);

	CHECK( padded.get_rank() == 2 );
	CHECK( padded.get_extent(0) == 5 );
	CHECK( padded.get_extent(1) == 1 );
	CHECK( padded.get_stride(0) == 2 );
	CHECK( padded.get_stride(1) == 1 );
}

TEST_CASE(
	"pad_as_row should read a vector core as a matrix of one row",
	"[operand_core]"
)
{
	const operand_core vector_core(1, {{ 5, 0 }}, {{ 2, 0 }});

	const auto padded = pad_as_row(vector_core);

	CHECK( padded.get_rank() == 2 );
	CHECK( padded.get_extent(0) == 1 );
	CHECK( padded.get_extent(1) == 5 );
	CHECK( padded.get_stride(0) == 1 );
	CHECK( padded.get_stride(1) == 2 );
}
