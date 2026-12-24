// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_mean_tally.hpp> // editorconfig-checker-disable-line

using namespace rexlib::cpu;

TEST_CASE(
	"half_spectrum_mean_tally should add the sums of two parts of a shell",
	"[half_spectrum_mean_tally]"
)
{
	const half_spectrum_mean_tally tally{};

	CHECK( tally.merge(2.5, -4.0) == -1.5 );
}

TEST_CASE(
	"half_spectrum_mean_tally should divide the sum of a shell by the number "
	"of its frequencies",
	"[half_spectrum_mean_tally]"
)
{
	const half_spectrum_mean_tally tally{};

	CHECK( tally.finalize(-9.0, 4) == -2.25 );
}
