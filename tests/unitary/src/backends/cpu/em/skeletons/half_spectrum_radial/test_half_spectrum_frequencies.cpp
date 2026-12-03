// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_frequencies.hpp> // editorconfig-checker-disable-line

using namespace rexlib::cpu;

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
