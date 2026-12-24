// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/power/abs2_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"abs2_functor should multiply an integer by itself",
	"[abs2_functor]"
)
{
	const abs2_functor abs2;

	CHECK( abs2(7) == 49 );
	CHECK( abs2(std::int8_t(-5)) == 25 );
	CHECK( abs2(std::uint64_t(4000000000)) == 16000000000000000000U );
	CHECK( std::is_same<decltype(abs2(std::int8_t(2))), std::int8_t>::value );
}

TEST_CASE(
	"abs2_functor should wrap the square of an integer to its type",
	"[abs2_functor]"
)
{
	const abs2_functor abs2;

	CHECK( abs2(std::int8_t(12)) == -112 );
	CHECK( abs2(std::uint16_t(65535)) == 1 );
	CHECK( abs2(std::numeric_limits<std::int32_t>::max()) == 1 );
	CHECK( abs2(std::numeric_limits<std::int32_t>::min()) == 0 );
	CHECK( abs2(std::numeric_limits<std::uint32_t>::max()) == 1U );
	CHECK( abs2(std::numeric_limits<std::int64_t>::max()) == 1 );
	CHECK( abs2(std::numeric_limits<std::int64_t>::min()) == 0 );
	CHECK( abs2(std::numeric_limits<std::uint64_t>::max()) == 1U );
}

TEST_CASE(
	"abs2_functor should multiply a floating point element by itself",
	"[abs2_functor]"
)
{
	const abs2_functor abs2;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( abs2(1.5) == 2.25 );
	CHECK( abs2(-3.0F) == 9.0F );
	CHECK( abs2(-infinity) == infinity );
	CHECK( std::isnan(abs2(nan)) );
	CHECK( std::is_same<decltype(abs2(1.0F)), float>::value );
}

TEST_CASE(
	"abs2_functor should add the squares of the parts of a complex element",
	"[abs2_functor]"
)
{
	const abs2_functor abs2;
	const std::complex<float> standard(-3.0F, 4.0F);
	const rexlib::test::stand_in_complex<double> stand_in(1.5, -2.0);

	CHECK( abs2(standard) == 25.0F );
	CHECK( abs2(stand_in) == 6.25 );
	CHECK( std::is_same<decltype(abs2(standard)), float>::value );
	CHECK( std::is_same<decltype(abs2(stand_in)), double>::value );
}

TEST_CASE(
	"abs2_functor should return a not-a-number for a complex element with a "
	"part that is one, and infinity for one with an infinite part",
	"[abs2_functor]"
)
{
	const abs2_functor abs2;
	using complex = std::complex<double>;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( abs2(complex(-infinity, 2.0)) == infinity );
	CHECK( abs2(complex(0.0, infinity)) == infinity );
	CHECK( std::isnan(abs2(complex(nan, 2.0))) );
	CHECK( std::isnan(abs2(complex(infinity, nan))) );
}
