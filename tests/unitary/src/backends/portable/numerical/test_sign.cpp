// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/sign.hpp>

#include "../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"sign_of should return a boolean as it is",
	"[sign]"
)
{
	CHECK( sign_of(true) );
	CHECK_FALSE( sign_of(false) );
}

TEST_CASE(
	"sign_of should tell a positive unsigned element from zero",
	"[sign]"
)
{
	CHECK( sign_of(std::uint8_t(0)) == std::uint8_t(0) );
	CHECK( sign_of(std::uint8_t(200)) == std::uint8_t(1) );
	CHECK( sign_of(std::uint64_t(7)) == std::uint64_t(1) );
}

TEST_CASE(
	"sign_of should tell negative, zero and positive signed elements apart",
	"[sign]"
)
{
	CHECK( sign_of(std::int8_t(-128)) == std::int8_t(-1) );
	CHECK( sign_of(std::int8_t(0)) == std::int8_t(0) );
	CHECK( sign_of(std::int8_t(127)) == std::int8_t(1) );
	CHECK( sign_of(std::int64_t(-9)) == std::int64_t(-1) );
}

TEST_CASE(
	"sign_of should tell negative, zero and positive floating point "
	"elements apart",
	"[sign]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( sign_of(-2.5) == -1.0 );
	CHECK( sign_of(0.0) == 0.0 );
	CHECK( sign_of(-0.0) == 0.0 );
	CHECK( sign_of(2.5F) == 1.0F );
	CHECK( sign_of(infinity) == 1.0 );
	CHECK( sign_of(-infinity) == -1.0 );
}

TEST_CASE(
	"sign_of should return a not-a-number as it is",
	"[sign]"
)
{
	CHECK( std::isnan(sign_of(std::numeric_limits<float>::quiet_NaN())) );
	CHECK( std::isnan(sign_of(std::numeric_limits<double>::quiet_NaN())) );
}

TEST_CASE(
	"sign_of should divide a complex element by its magnitude",
	"[sign]"
)
{
	const auto sign = sign_of(std::complex<double>(3.0, -4.0));

	CHECK( sign == std::complex<double>(0.6, -0.8) );
}

TEST_CASE(
	"sign_of should return a complex zero as it is",
	"[sign]"
)
{
	const std::complex<float> zero(0.0F, 0.0F);

	CHECK( sign_of(zero) == zero );
}

TEST_CASE(
	"sign_of should divide a complex element of another library by its "
	"magnitude",
	"[sign]"
)
{
	using complex = rexlib::test::stand_in_complex<double>;

	CHECK( sign_of(complex(3.0, -4.0)) == complex(0.6, -0.8) );
	CHECK( sign_of(complex(0.0, 0.0)) == complex(0.0, 0.0) );
}
