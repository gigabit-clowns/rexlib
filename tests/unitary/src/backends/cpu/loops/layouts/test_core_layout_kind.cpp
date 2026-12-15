// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/layouts/core_layout_kind.hpp>

#include <core/layout/operand_core.hpp>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"classify_core_layout should recognise a contiguous vector",
	"[core_layout_kind]"
)
{
	const operand_core contiguous(1, {{ 5, 0 }}, {{ 1, 0 }});
	CHECK(
		classify_core_layout(contiguous) == core_layout_kind::vector_contiguous
	);

	const operand_core strided(1, {{ 5, 0 }}, {{ 2, 0 }});
	CHECK( classify_core_layout(strided) == core_layout_kind::generic );
}

TEST_CASE(
	"classify_core_layout should recognise a row-major contiguous matrix",
	"[core_layout_kind]"
)
{
	const operand_core core(2, {{ 2, 3 }}, {{ 3, 1 }});

	CHECK(
		classify_core_layout(core) == core_layout_kind::row_major_contiguous
	);
}

TEST_CASE(
	"classify_core_layout should recognise a column-major contiguous matrix",
	"[core_layout_kind]"
)
{
	const operand_core core(2, {{ 2, 3 }}, {{ 1, 2 }});

	CHECK(
		classify_core_layout(core) ==
		core_layout_kind::column_major_contiguous
	);
}

TEST_CASE(
	"classify_core_layout should fall back to generic for any other stride",
	"[core_layout_kind]"
)
{
	const operand_core core(2, {{ 2, 3 }}, {{ 5, 2 }});

	CHECK( classify_core_layout(core) == core_layout_kind::generic );
}

TEST_CASE(
	"classify_core_layout should not count the stride of an axis of one "
	"element",
	"[core_layout_kind]"
)
{
	// A row and a column of contiguous elements, whatever their other axis
	// is said to step by.
	const operand_core row(2, {{ 1, 4 }}, {{ 7, 1 }});
	const operand_core column(2, {{ 4, 1 }}, {{ 1, 7 }});
	CHECK(
		classify_core_layout(row) == core_layout_kind::row_major_contiguous
	);
	CHECK(
		classify_core_layout(column) == core_layout_kind::row_major_contiguous
	);

	// The elements themselves still have to be contiguous.
	const operand_core strided_row(2, {{ 1, 4 }}, {{ 7, 2 }});
	const operand_core strided_column(2, {{ 4, 1 }}, {{ 2, 7 }});
	CHECK( classify_core_layout(strided_row) == core_layout_kind::generic );
	CHECK( classify_core_layout(strided_column) == core_layout_kind::generic );
}

TEST_CASE(
	"classify_core_layout should read a padded contiguous vector as "
	"row-major",
	"[core_layout_kind]"
)
{
	const operand_core vector_core(1, {{ 4, 0 }}, {{ 1, 0 }});

	CHECK(
		classify_core_layout(pad_as_row(vector_core)) ==
		core_layout_kind::row_major_contiguous
	);
	CHECK(
		classify_core_layout(pad_as_column(vector_core)) ==
		core_layout_kind::row_major_contiguous
	);
}

TEST_CASE(
	"is_row_major_compatible and is_column_major_compatible should accept "
	"their own order and a contiguous vector",
	"[core_layout_kind]"
)
{
	CHECK( is_row_major_compatible(core_layout_kind::row_major_contiguous) );
	CHECK(
		!is_column_major_compatible(core_layout_kind::row_major_contiguous)
	);

	CHECK(
		is_column_major_compatible(core_layout_kind::column_major_contiguous)
	);
	CHECK(
		!is_row_major_compatible(core_layout_kind::column_major_contiguous)
	);

	CHECK( is_row_major_compatible(core_layout_kind::vector_contiguous) );
	CHECK( is_column_major_compatible(core_layout_kind::vector_contiguous) );

	CHECK_FALSE( is_row_major_compatible(core_layout_kind::generic) );
	CHECK_FALSE( is_column_major_compatible(core_layout_kind::generic) );
}
