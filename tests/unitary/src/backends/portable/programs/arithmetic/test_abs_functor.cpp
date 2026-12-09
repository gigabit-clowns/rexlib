// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/abs_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"abs_functor should return an unsigned element as it is",
	"[abs_functor]"
)
{
	const abs_functor abs;

	CHECK( abs(std::uint8_t(200)) == std::uint8_t(200) );
	CHECK( abs(std::uint64_t(7)) == 7U );
}

TEST_CASE(
	"abs_functor should drop the sign of a signed integer",
	"[abs_functor]"
)
{
	const abs_functor abs;

	CHECK( abs(-5) == 5 );
	CHECK( abs(5) == 5 );
	CHECK( abs(std::int8_t(-127)) == std::int8_t(127) );
	CHECK( abs(std::int64_t(-9000000000)) == 9000000000 );
}

TEST_CASE(
	"abs_functor should return the lowest signed integer as it is",
	"[abs_functor]"
)
{
	const abs_functor abs;

	const auto lowest32 = std::numeric_limits<std::int32_t>::lowest();
	const auto lowest64 = std::numeric_limits<std::int64_t>::lowest();

	CHECK( abs(std::int8_t(-128)) == std::int8_t(-128) );
	CHECK( abs(std::int16_t(-32768)) == std::int16_t(-32768) );
	CHECK( abs(lowest32) == lowest32 );
	CHECK( abs(lowest64) == lowest64 );
}

TEST_CASE(
	"abs_functor should return a real element in its own type",
	"[abs_functor]"
)
{
	const abs_functor abs;

	CHECK( std::is_same<decltype(abs(std::int8_t(1))), std::int8_t>::value );
	CHECK( std::is_same<decltype(abs(std::uint8_t(1))), std::uint8_t>::value );
	CHECK( std::is_same<decltype(abs(1.0F)), float>::value );
}

TEST_CASE(
	"abs_functor should drop the sign of a floating point element",
	"[abs_functor]"
)
{
	const abs_functor abs;
	const auto infinity = std::numeric_limits<float>::infinity();

	CHECK( abs(-2.5) == 2.5 );
	CHECK( abs(2.5F) == 2.5F );
	CHECK( abs(-infinity) == infinity );
	CHECK_FALSE( std::signbit(abs(-0.0)) );
	CHECK( std::isnan(abs(std::numeric_limits<double>::quiet_NaN())) );
}

TEST_CASE(
	"abs_functor should return the magnitude of a complex element",
	"[abs_functor]"
)
{
	const abs_functor abs;
	const std::complex<float> standard(3.0F, -4.0F);
	const rexlib::test::stand_in_complex<double> stand_in(-3.0, 4.0);

	CHECK( abs(standard) == 5.0F );
	CHECK( abs(stand_in) == 5.0 );
	CHECK( std::is_same<decltype(abs(standard)), float>::value );
	CHECK( std::is_same<decltype(abs(stand_in)), double>::value );
}
