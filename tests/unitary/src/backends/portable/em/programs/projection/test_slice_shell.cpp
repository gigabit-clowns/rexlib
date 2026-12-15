// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp> // editorconfig-checker-disable-line

#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"get_slice_shell should round the magnitude of a frequency, with halves "
	"up",
	"[slice_shell]"
)
{
	CHECK( get_slice_shell(9, 0, 0) == 0 );
	CHECK( get_slice_shell(9, 1, 1) == 1 );
	// |(1, 2)| = 2.24, |(2, 2)| = 2.83 and |(3, 3)| = 4.24.
	CHECK( get_slice_shell(9, 1, -2) == 2 );
	CHECK( get_slice_shell(9, 2, 2) == 3 );
	CHECK( get_slice_shell(9, -3, 3) == 4 );
}

TEST_CASE(
	"get_slice_shell should leave out the shells beyond n / 2",
	"[slice_shell]"
)
{
	// n = 9: n / 2 = 4, and |(4, 1)| = 4.12, |(3, 3)| = 4.24, |(4, 2)| = 4.47,
	// |(3, 4)| = 5.
	CHECK( get_slice_shell(9, 4, 0) == 4 );
	CHECK( get_slice_shell(9, 4, -1) == 4 );
	CHECK( get_slice_shell(9, 3, 3) == 4 );
	CHECK( get_slice_shell(9, 4, 2) == 4 );
	CHECK( get_slice_shell(9, 3, 4) == -1 );
	CHECK( get_slice_shell(9, -4, -4) == -1 );
}

TEST_CASE(
	"get_slice_shell should leave out the Nyquist row and column of an even "
	"extent",
	"[slice_shell]"
)
{
	CHECK( get_slice_shell(8, 4, 0) == -1 );
	CHECK( get_slice_shell(8, -4, 0) == -1 );
	CHECK( get_slice_shell(8, 0, 4) == -1 );
	CHECK( get_slice_shell(8, 0, -4) == -1 );
	CHECK( get_slice_shell(8, 3, 0) == 3 );
	CHECK( get_slice_shell(8, 3, -2) == 4 );
}

TEST_CASE(
	"get_slice_shell should hold only the frequency 0 of an extent of 1",
	"[slice_shell]"
)
{
	CHECK( get_slice_shell(1, 0, 0) == 0 );
	CHECK( get_slice_shell(2, 0, 0) == 0 );
	CHECK( get_slice_shell(2, 1, 0) == -1 );
}
