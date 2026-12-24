// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/spectrum_transfer_table.hpp>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"spectrum_transfer_table should hold the core and the disc it is given",
	"[spectrum_transfer_table]"
)
{
	const spectrum_transfer_table table(
		operand_core(2, {{ 6, 4, 1 }}, {{ 9, 2, 0 }}),
		slice_disc(6, 2)
	);

	CHECK( table.get_core().get_extent(0) == 6 );
	CHECK( table.get_core().get_stride(0) == 9 );
	CHECK( table.get_core().get_stride(1) == 2 );
	CHECK( table.get_disc().get_extent() == 6 );
	CHECK( table.get_disc().get_last_shell() == 2 );
}

TEST_CASE(
	"spectrum_transfer_table should be contiguous when no gap parts the "
	"samples nor the rows",
	"[spectrum_transfer_table]"
)
{
	const slice_disc disc(6, 2);
	const auto is_contiguous = [&] (
		std::ptrdiff_t row_stride,
		std::ptrdiff_t column_stride
	)
	{
		return spectrum_transfer_table(
			operand_core(2, {{ 6, 4, 1 }}, {{ row_stride, column_stride, 0 }}),
			disc
		).is_contiguous();
	};

	CHECK( is_contiguous(4, 1) );
	CHECK_FALSE( is_contiguous(5, 1) );
	CHECK_FALSE( is_contiguous(8, 2) );
	CHECK_FALSE( is_contiguous(-4, 1) );
	CHECK_FALSE( is_contiguous(1, 6) );
	CHECK_FALSE( is_contiguous(0, 1) );
}
