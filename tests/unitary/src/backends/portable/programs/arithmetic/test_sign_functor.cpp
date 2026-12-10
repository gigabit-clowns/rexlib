// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/sign_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"sign_functor should tell negative, zero and positive integers apart",
	"[sign_functor]"
)
{
	const sign_functor sign;

	CHECK( sign(std::int8_t(-128)) == std::int8_t(-1) );
	CHECK( sign(std::int32_t(0)) == 0 );
	CHECK( sign(std::int64_t(9)) == 1 );
	CHECK( sign(std::uint8_t(0)) == std::uint8_t(0) );
	CHECK( sign(std::uint8_t(200)) == std::uint8_t(1) );
}

TEST_CASE(
	"sign_functor should tell negative, zero and positive floating point "
	"elements apart",
	"[sign_functor]"
)
{
	const sign_functor sign;

	CHECK( sign(-2.5) == -1.0 );
	CHECK( sign(0.0F) == 0.0F );
	CHECK( sign(2.5F) == 1.0F );
	CHECK( std::isnan(sign(std::numeric_limits<float>::quiet_NaN())) );
}

TEST_CASE(
	"sign_functor should divide a complex element by its magnitude",
	"[sign_functor]"
)
{
	const sign_functor sign;
	using standard = std::complex<double>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK( sign(standard(3.0, -4.0)) == standard(0.6, -0.8) );
	CHECK( sign(standard(0.0, 0.0)) == standard(0.0, 0.0) );
	CHECK( sign(stand_in(3.0, -4.0)) == stand_in(0.6, -0.8) );
}
