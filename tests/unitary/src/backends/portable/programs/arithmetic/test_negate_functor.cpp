// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/negate_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"negate_functor should change the sign of an element",
	"[negate_functor]"
)
{
	const negate_functor negate;

	CHECK( negate(5) == -5 );
	CHECK( negate(std::int64_t(-9)) == 9 );
	CHECK( negate(std::int16_t(0)) == std::int16_t(0) );
	CHECK( negate(1.5F) == -1.5F );
	CHECK( negate(-2.5) == 2.5 );
}

TEST_CASE(
	"negate_functor should return the lowest signed integer as it is",
	"[negate_functor]"
)
{
	const negate_functor negate;

	CHECK( negate(std::int8_t(-128)) == std::int8_t(-128) );
	CHECK( negate(std::int16_t(-32768)) == std::int16_t(-32768) );
}

TEST_CASE(
	"negate_functor should change the sign of a floating point zero",
	"[negate_functor]"
)
{
	const negate_functor negate;

	CHECK( std::signbit(negate(0.0)) );
	CHECK_FALSE( std::signbit(negate(-0.0F)) );
}

TEST_CASE(
	"negate_functor should change the sign of both parts of a complex "
	"element",
	"[negate_functor]"
)
{
	const negate_functor negate;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK( negate(standard(1.0F, -2.0F)) == standard(-1.0F, 2.0F) );
	CHECK( negate(stand_in(1.0, -2.0)) == stand_in(-1.0, 2.0) );
}
