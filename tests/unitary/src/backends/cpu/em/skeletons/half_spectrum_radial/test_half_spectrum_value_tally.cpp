// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_value_tally.hpp> // editorconfig-checker-disable-line

using namespace rexlib::cpu;

TEST_CASE(
	"half_spectrum_value_tally should add an element as many times as "
	"frequencies it stands for",
	"[half_spectrum_value_tally]"
)
{
	const half_spectrum_value_tally tally{};

	CHECK( tally(10.0, 1.0, -3.5) == 6.5 );
	CHECK( tally(10.0, 2.0, -3.5) == 3.0 );
}
