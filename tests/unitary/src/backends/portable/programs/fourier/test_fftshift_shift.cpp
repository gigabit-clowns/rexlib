// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/fourier/fftshift_shift.hpp>

#include <cstddef>

using namespace rexlib::portable;

TEST_CASE(
	"fftshift_shift_policy should move the zero frequency to the middle",
	"[fftshift_shift]"
)
{
	CHECK( fftshift_shift_policy::shift_amount(0) == 0 );
	CHECK( fftshift_shift_policy::shift_amount(1) == 0 );
	CHECK( fftshift_shift_policy::shift_amount(4) == 2 );
	CHECK( fftshift_shift_policy::shift_amount(5) == 2 );
}

TEST_CASE(
	"ifftshift_shift_policy should move the middle back to index zero",
	"[fftshift_shift]"
)
{
	CHECK( ifftshift_shift_policy::shift_amount(0) == 0 );
	CHECK( ifftshift_shift_policy::shift_amount(1) == 1 );
	CHECK( ifftshift_shift_policy::shift_amount(4) == 2 );
	CHECK( ifftshift_shift_policy::shift_amount(5) == 3 );
}

TEST_CASE(
	"ifftshift_shift_policy should undo fftshift_shift_policy",
	"[fftshift_shift]"
)
{
	for (std::size_t extent = 1; extent < 10; ++extent)
	{
		const auto there = fftshift_shift_policy::shift_amount(extent);
		const auto back = ifftshift_shift_policy::shift_amount(extent);
		CHECK( (there + back) % extent == 0 );
	}
}
