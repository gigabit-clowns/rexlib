// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/floor_divide_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"floor_divide_functor should round the quotient of two integers down",
	"[floor_divide_functor]"
)
{
	const floor_divide_functor floor_divide;

	CHECK( floor_divide(7, 3) == 2 );
	CHECK( floor_divide(-7, 3) == -3 );
	CHECK( floor_divide(7, -3) == -3 );
	CHECK( floor_divide(-7, -3) == 2 );
	CHECK(
		floor_divide(std::uint8_t(200), std::uint8_t(7)) == std::uint8_t(28)
	);
}

TEST_CASE(
	"floor_divide_functor should round the quotient of two floating "
	"point elements down",
	"[floor_divide_functor]"
)
{
	const floor_divide_functor floor_divide;

	CHECK( floor_divide(7.0, 2.0) == 3.0 );
	CHECK( floor_divide(-7.0, 2.0) == -4.0 );
	CHECK( floor_divide(7.5F, -2.0F) == -4.0F );
}
