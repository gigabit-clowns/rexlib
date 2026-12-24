// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_frequencies.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/numerical/rounded_square_root.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib::portable;

TEST_CASE(
	"half_spectrum_frequencies should keep the extent and count a shell "
	"per frequency of the last axis",
	"[half_spectrum_frequencies]"
)
{
	CHECK( half_spectrum_frequencies(8).get_extent() == 8 );
	CHECK( half_spectrum_frequencies(8).get_shell_count() == 5 );
	CHECK( half_spectrum_frequencies(9).get_shell_count() == 5 );
	CHECK( half_spectrum_frequencies(1).get_shell_count() == 1 );
}

TEST_CASE(
	"half_spectrum_frequencies should square the signed frequency of an "
	"element of an even axis",
	"[half_spectrum_frequencies]"
)
{
	const half_spectrum_frequencies frequencies(8);

	CHECK( frequencies.square_frequency(0) == 0 );
	CHECK( frequencies.square_frequency(3) == 9 );
	CHECK( frequencies.square_frequency(4) == 16 );
	CHECK( frequencies.square_frequency(5) == 9 );
	CHECK( frequencies.square_frequency(7) == 1 );
}

TEST_CASE(
	"half_spectrum_frequencies should square the signed frequency of an "
	"element of an odd axis",
	"[half_spectrum_frequencies]"
)
{
	const half_spectrum_frequencies frequencies(9);

	CHECK( frequencies.square_frequency(0) == 0 );
	CHECK( frequencies.square_frequency(4) == 16 );
	CHECK( frequencies.square_frequency(5) == 16 );
	CHECK( frequencies.square_frequency(8) == 1 );
}

TEST_CASE(
	"half_spectrum_frequencies should count once the frequencies that are "
	"their own opposites, and twice the others",
	"[half_spectrum_frequencies]"
)
{
	const half_spectrum_frequencies even(8);
	CHECK( even.get_multiplicity(0) == 1 );
	CHECK( even.get_multiplicity(1) == 2 );
	CHECK( even.get_multiplicity(3) == 2 );
	CHECK( even.get_multiplicity(4) == 1 );

	const half_spectrum_frequencies odd(9);
	CHECK( odd.get_multiplicity(0) == 1 );
	CHECK( odd.get_multiplicity(1) == 2 );
	CHECK( odd.get_multiplicity(4) == 2 );

	CHECK( half_spectrum_frequencies(1).get_multiplicity(0) == 1 );
}

namespace
{

/// Check the runs of every shell of a row against the shells of its
/// columns, one by one.
bool has_shell_runs(
	const half_spectrum_frequencies &frequencies,
	std::uint64_t leading_squared_radius
)
{
	const auto shell_count = frequencies.get_shell_count();
	std::vector<std::uint64_t> shells(shell_count);
	for (std::uint64_t column = 0; column < shell_count; ++column)
	{
		shells[column] = rounded_square_root(
			leading_squared_radius + column * column
		);
	}

	for (std::uint64_t shell = 0; shell < shell_count; ++shell)
	{
		const auto run = frequencies.get_shell_columns(
			shell,
			leading_squared_radius
		);
		if (run.end > shell_count)
		{
			return false;
		}
		for (std::uint64_t column = 0; column < shell_count; ++column)
		{
			const bool inside = run.first <= column && column < run.end;
			if (inside != (shells[column] == shell))
			{
				return false;
			}
		}
	}

	return true;
}

} // anonymous namespace

TEST_CASE(
	"half_spectrum_frequencies should give the columns of a shell in every "
	"row of small images and volumes",
	"[half_spectrum_frequencies]"
)
{
	for (std::size_t extent = 1; extent <= 64; ++extent)
	{
		const half_spectrum_frequencies frequencies(extent);
		for (std::size_t z = 0; z < extent; ++z)
		{
			for (std::size_t y = 0; y < extent; ++y)
			{
				const auto lead = frequencies.square_frequency(z) +
					frequencies.square_frequency(y);
				INFO( "extent " << extent << ", row " << z << ", " << y );
				REQUIRE( has_shell_runs(frequencies, lead) );
			}
		}
	}
}

TEST_CASE(
	"half_spectrum_frequencies should give the columns of a shell in every "
	"row of a volume of 512",
	"[half_spectrum_frequencies]"
)
{
	const half_spectrum_frequencies frequencies(512);
	std::size_t failures = 0;
	for (std::uint64_t z = 0; z <= 256; ++z)
	{
		for (std::uint64_t y = 0; y <= z; ++y)
		{
			failures += has_shell_runs(frequencies, z * z + y * y) ? 0 : 1;
		}
	}

	CHECK( failures == 0 );
}

TEST_CASE(
	"half_spectrum_frequencies should give no columns to a shell its row "
	"does not reach",
	"[half_spectrum_frequencies]"
)
{
	const half_spectrum_frequencies frequencies(8);

	const auto inside = frequencies.get_shell_columns(3, 16);
	CHECK( inside.first >= inside.end );
	const auto beyond = frequencies.get_shell_columns(0, 1);
	CHECK( beyond.first >= beyond.end );
	const auto origin = frequencies.get_shell_columns(0, 0);
	CHECK( origin.first == 0 );
	CHECK( origin.end == 1 );
	const auto last = frequencies.get_shell_columns(4, 0);
	CHECK( last.first == 4 );
	CHECK( last.end == 5 );
}

TEST_CASE(
	"half_spectrum_frequencies should count the frequencies of a run as the "
	"sum of those of its columns",
	"[half_spectrum_frequencies]"
)
{
	const half_spectrum_frequencies even(8);
	CHECK( even.count_frequencies({0, 5}) == 8 );
	CHECK( even.count_frequencies({0, 1}) == 1 );
	CHECK( even.count_frequencies({1, 4}) == 6 );
	CHECK( even.count_frequencies({3, 5}) == 3 );
	CHECK( even.count_frequencies({4, 5}) == 1 );

	const half_spectrum_frequencies odd(9);
	CHECK( odd.count_frequencies({0, 5}) == 9 );
	CHECK( odd.count_frequencies({3, 5}) == 4 );

	CHECK( half_spectrum_frequencies(1).count_frequencies({0, 1}) == 1 );
	CHECK( half_spectrum_frequencies(2).count_frequencies({0, 2}) == 2 );
}

TEST_CASE(
	"half_spectrum_frequencies should count no frequencies in an empty run",
	"[half_spectrum_frequencies]"
)
{
	const half_spectrum_frequencies frequencies(8);

	CHECK( frequencies.count_frequencies({0, 0}) == 0 );
	CHECK( frequencies.count_frequencies({5, 5}) == 0 );
}

TEST_CASE(
	"half_spectrum_slabs should cut the rows into about as many slabs as "
	"rows in a slab",
	"[half_spectrum_slabs]"
)
{
	const half_spectrum_slabs plane(64);
	CHECK( plane.get_rows_per_slab() == 8 );
	CHECK( plane.get_slab_count() == 8 );
	CHECK( plane.get_first_row(3) == 24 );
	CHECK( plane.get_end_row(7) == 64 );

	const half_spectrum_slabs ragged(10);
	CHECK( ragged.get_rows_per_slab() == 3 );
	CHECK( ragged.get_slab_count() == 4 );
	CHECK( ragged.get_first_row(3) == 9 );
	CHECK( ragged.get_end_row(3) == 10 );

	const half_spectrum_slabs single(1);
	CHECK( single.get_rows_per_slab() == 1 );
	CHECK( single.get_slab_count() == 1 );
	CHECK( single.get_end_row(0) == 1 );

	const half_spectrum_slabs pair(2);
	CHECK( pair.get_rows_per_slab() == 1 );
	CHECK( pair.get_slab_count() == 2 );
}
