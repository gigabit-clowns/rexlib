// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/slice_insertion/alternating_sign.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"alternating_sign should give -1 along x at an odd frequency",
	"[alternating_sign]"
)
{
	const alternating_sign<float> phase;

	CHECK( phase.get_x_factor(0) == 1.0F );
	CHECK( phase.get_x_factor(1) == -1.0F );
	CHECK( phase.get_x_factor(4) == 1.0F );
	CHECK( phase.get_x_factor(7) == -1.0F );
}

TEST_CASE(
	"alternating_sign should give -1 for a row whose stored indices sum to "
	"an odd number",
	"[alternating_sign]"
)
{
	const alternating_sign<double> phase;

	CHECK( phase.get_row_factor(0, 0) == 1.0 );
	CHECK( phase.get_row_factor(1, 0) == -1.0 );
	CHECK( phase.get_row_factor(3, 4) == -1.0 );
	CHECK( phase.get_row_factor(7, 7) == 1.0 );
}
