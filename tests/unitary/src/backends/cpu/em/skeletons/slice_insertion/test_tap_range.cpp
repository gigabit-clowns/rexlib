// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/slice_insertion/tap_range.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"tap_range should keep the taps it was given",
	"[tap_range]"
)
{
	const tap_range taps(1, 3);

	CHECK( taps.get_begin() == 1 );
	CHECK( taps.get_end() == 3 );
	CHECK_FALSE( taps.is_empty() );
	CHECK( tap_range(2, 2).is_empty() );
	CHECK( tap_range(3, 1).is_empty() );
}

TEST_CASE(
	"tap_range should keep every tap of a sample within the range of voxels",
	"[tap_range]"
)
{
	const auto taps = tap_range::clip(3, 4, 0, 10);

	CHECK( taps.get_begin() == 0 );
	CHECK( taps.get_end() == 4 );
}

TEST_CASE(
	"tap_range should drop the taps of a sample below or above the range of "
	"voxels",
	"[tap_range]"
)
{
	// Voxels -2 to 1, of which 0 and 1 are in [0, 5].
	const auto below = tap_range::clip(-2, 4, 0, 5);
	CHECK( below.get_begin() == 2 );
	CHECK( below.get_end() == 4 );

	// Voxels 4 to 7, of which 4 and 5 are in [0, 5].
	const auto above = tap_range::clip(4, 4, 0, 5);
	CHECK( above.get_begin() == 0 );
	CHECK( above.get_end() == 2 );

	// Voxels -3 to -2 against [-1, 1].
	CHECK( tap_range::clip(-3, 2, -1, 1).is_empty() );
}
