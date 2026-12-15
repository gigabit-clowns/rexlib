// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_resize.hpp> // editorconfig-checker-disable-line

#include <cstddef>
#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"get_resized_source_row should keep the frequencies both extents hold "
	"when cropping",
	"[half_spectrum_resize]"
)
{
	// From 8 rows (0 1 2 3 -4 -3 -2 -1) to 5 (0 1 2 -2 -1).
	const std::int32_t expected[] = {0, 1, 2, 6, 7};
	for (std::int32_t row = 0; row < 5; ++row)
	{
		CHECK(
			get_resized_source_row(row, std::int32_t(5), std::int32_t(8)) ==
			expected[row]
		);
	}
}

TEST_CASE(
	"get_resized_source_row should give -1 for the frequencies a padded "
	"spectrum lacks",
	"[half_spectrum_resize]"
)
{
	// From 4 rows (0 1 -2 -1) to 7 (0 1 2 3 -3 -2 -1): 2, 3 and -3 are
	// not held.
	const std::ptrdiff_t expected[] = {0, 1, -1, -1, -1, 2, 3};
	for (std::ptrdiff_t row = 0; row < 7; ++row)
	{
		CHECK(
			get_resized_source_row(row, std::ptrdiff_t(7), std::ptrdiff_t(4))
			== expected[row]
		);
	}
}

TEST_CASE(
	"get_resized_source_row should map the Nyquist row of an even extent "
	"to -n / 2",
	"[half_spectrum_resize]"
)
{
	// From 6 rows (0 1 2 -3 -2 -1) to 4 (0 1 -2 -1), and back.
	CHECK( get_resized_source_row(2, 4, 6) == 4 );
	CHECK( get_resized_source_row(4, 6, 4) == 2 );
	CHECK( get_resized_source_row(3, 6, 4) == -1 );
}

TEST_CASE(
	"get_resized_source_row should be the identity for equal extents",
	"[half_spectrum_resize]"
)
{
	for (std::int32_t n = 1; n <= 8; ++n)
	{
		for (std::int32_t row = 0; row < n; ++row)
		{
			CHECK( get_resized_source_row(row, n, n) == row );
		}
	}
}

TEST_CASE(
	"get_resized_column_count should give the smaller half width",
	"[half_spectrum_resize]"
)
{
	CHECK( get_resized_column_count(8, 5) == 3 );
	CHECK( get_resized_column_count(5, 8) == 3 );
	CHECK( get_resized_column_count(7, 6) == 4 );
	CHECK( get_resized_column_count(std::size_t(1), std::size_t(9)) == 1 );
}
