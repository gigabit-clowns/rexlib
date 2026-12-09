// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/modulo_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"modulo_functor should give the remainder the sign of an integer "
	"divisor",
	"[modulo_functor]"
)
{
	const modulo_functor modulo;

	CHECK( modulo(7, 3) == 1 );
	CHECK( modulo(-7, 3) == 2 );
	CHECK( modulo(7, -3) == -2 );
	CHECK( modulo(-7, -3) == -1 );
	CHECK( modulo(std::uint8_t(200), std::uint8_t(7)) == std::uint8_t(4) );
}

TEST_CASE(
	"modulo_functor should give the remainder the sign of a floating "
	"point divisor",
	"[modulo_functor]"
)
{
	const modulo_functor modulo;

	CHECK( modulo(7.5, 2.0) == 1.5 );
	CHECK( modulo(-7.5, 2.0) == 0.5 );
	CHECK( modulo(7.5F, -2.0F) == -0.5F );
}
