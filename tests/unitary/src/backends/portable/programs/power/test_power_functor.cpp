// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/power_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"power_functor should raise an integer to a non-negative integer",
	"[power_functor]"
)
{
	const power_functor power;

	CHECK( power(2, 10) == 1024 );
	CHECK( power(std::int8_t(-3), std::int8_t(3)) == -27 );
	CHECK( power(std::uint16_t(7), std::uint16_t(0)) == 1 );
	CHECK( power(std::int64_t(3), std::int64_t(39)) == 4052555153018976267 );
	CHECK(
		std::is_same<
			decltype(power(std::int8_t(2), std::int8_t(2))),
			std::int8_t
		>::value
	);
}

TEST_CASE(
	"power_functor should wrap the power of two integers to their type",
	"[power_functor]"
)
{
	const power_functor power;

	CHECK( power(std::uint8_t(2), std::uint8_t(9)) == 0 );
	CHECK( power(std::int8_t(3), std::int8_t(5)) == -13 );
	CHECK( power(std::int32_t(3), std::int32_t(21)) == 1870418611 );
	CHECK( power(std::uint64_t(2), std::uint64_t(64)) == 0U );
	CHECK(
		power(std::int64_t(-2), std::int64_t(63)) ==
		std::numeric_limits<std::int64_t>::min()
	);
}

TEST_CASE(
	"power_functor should truncate the power of a negative integer exponent "
	"towards zero",
	"[power_functor]"
)
{
	const power_functor power;

	CHECK( power(2, -1) == 0 );
	CHECK( power(1, -5) == 1 );
	CHECK( power(-1, -3) == -1 );
	CHECK( power(-1, -2) == 1 );
}

TEST_CASE(
	"power_functor should raise a floating point element to another",
	"[power_functor]"
)
{
	const power_functor power;

	CHECK_THAT( power(2.0, 0.5), WithinRel(1.4142135623730951, 1e-14) );
	CHECK_THAT( power(2.0F, 3.0F), WithinRel(8.0F, 1e-6F) );
	CHECK( power(0.0, 0.0) == 1.0 );
	CHECK( std::isnan(power(-8.0, 0.5)) );
	CHECK( std::is_same<decltype(power(1.0F, 1.0F)), float>::value );
}

TEST_CASE(
	"power_functor should raise a complex element to another",
	"[power_functor]"
)
{
	const power_functor power;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	{
		const auto result = power(standard(0.0F, 1.0F), standard(2.0F, 0.0F));
		CHECK_THAT( result.real(), WithinAbs(-1.0, 1e-6) );
		CHECK_THAT( result.imag(), WithinAbs(0.0, 1e-6) );
	}
	{
		const auto result = power(stand_in(1.0, 1.0), stand_in(2.0, 0.0));
		CHECK_THAT( result.real(), WithinAbs(0.0, 1e-12) );
		CHECK_THAT( result.imag(), WithinAbs(2.0, 1e-12) );
	}
}
