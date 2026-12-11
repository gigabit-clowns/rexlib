// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "value_domain.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

using namespace rexlib;
using rexlib::cuda::value_domain;

TEST_CASE(
	"value_domain should be automatic by default",
	"[value_domain][cpu]"
)
{
	const value_domain domain;

	CHECK( domain.is_automatic() );
	CHECK( domain.describe() == "automatic" );
}

TEST_CASE(
	"value_domain should hold the interval between its bounds",
	"[value_domain][cpu]"
)
{
	const value_domain domain(-1.5, 2.0);

	CHECK_FALSE( domain.is_automatic() );
	CHECK( domain.get_low() == -1.5 );
	CHECK( domain.get_high() == 2.0 );
	CHECK( domain.describe() == "[-1.5, 2]" );
}

TEST_CASE(
	"value_domain should reject bounds out of order or not finite",
	"[value_domain][cpu]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK_THROWS_AS( value_domain(2.0, 1.0), std::invalid_argument );
	CHECK_THROWS_AS( value_domain(0.0, infinity), std::invalid_argument );
	CHECK_THROWS_AS( value_domain(nan, 1.0), std::invalid_argument );
}

TEST_CASE(
	"make_type_range should give the values every element of a type holds",
	"[value_domain][cpu]"
)
{
	const auto boolean = value_domain::make_type_range(numerical_type::boolean);
	const auto int8 = value_domain::make_type_range(numerical_type::int8);
	const auto uint16 = value_domain::make_type_range(numerical_type::uint16);
	const auto float16 = value_domain::make_type_range(numerical_type::float16);
	const auto complex_float32 =
		value_domain::make_type_range(numerical_type::complex_float32);

	CHECK( boolean.get_low() == 0.0 );
	CHECK( boolean.get_high() == 1.0 );
	CHECK( int8.get_low() == -128.0 );
	CHECK( int8.get_high() == 127.0 );
	CHECK( uint16.get_low() == 0.0 );
	CHECK( uint16.get_high() == 65535.0 );
	CHECK( float16.get_low() == -65504.0 );
	CHECK( float16.get_high() == 65504.0 );
	CHECK(
		complex_float32.get_high() ==
		static_cast<double>(std::numeric_limits<float>::max())
	);
}

TEST_CASE(
	"make_type_range should keep the 64 bit integers inside their range",
	"[value_domain][cpu]"
)
{
	const auto int64 = value_domain::make_type_range(numerical_type::int64);
	const auto uint64 = value_domain::make_type_range(numerical_type::uint64);

	CHECK(
		static_cast<std::int64_t>(int64.get_low()) ==
		std::numeric_limits<std::int64_t>::lowest()
	);
	CHECK( int64.get_high() < std::ldexp(1.0, 63) );
	CHECK( std::nextafter(int64.get_high(), 1e300) == std::ldexp(1.0, 63) );
	CHECK( uint64.get_low() == 0.0 );
	CHECK( uint64.get_high() < std::ldexp(1.0, 64) );
	CHECK( std::nextafter(uint64.get_high(), 1e300) == std::ldexp(1.0, 64) );
}

TEST_CASE(
	"make_type_range should reject what is not an element type",
	"[value_domain][cpu]"
)
{
	CHECK_THROWS_AS(
		value_domain::make_type_range(numerical_type::unknown),
		std::invalid_argument
	);
}

TEST_CASE(
	"intersect should give the values both domains hold",
	"[value_domain][cpu]"
)
{
	const value_domain automatic;
	const value_domain first(-4.0, 2.0);
	const value_domain second(0.0, 8.0);

	const auto both = first.intersect(second);
	const auto from_automatic = automatic.intersect(first);
	const auto into_automatic = first.intersect(automatic);

	CHECK( both.get_low() == 0.0 );
	CHECK( both.get_high() == 2.0 );
	CHECK( from_automatic.get_low() == -4.0 );
	CHECK( from_automatic.get_high() == 2.0 );
	CHECK( into_automatic.get_low() == -4.0 );
	CHECK( automatic.intersect(automatic).is_automatic() );
	CHECK_THROWS_AS(
		first.intersect(value_domain(3.0, 4.0)),
		std::invalid_argument
	);
}

TEST_CASE(
	"make_notable should give the notable values no interval restricts",
	"[value_domain][cpu]"
)
{
	const auto domain = value_domain::make_notable();

	CHECK( domain.is_notable() );
	CHECK_FALSE( domain.is_automatic() );
	CHECK( domain.get_low() == -std::numeric_limits<double>::infinity() );
	CHECK( domain.get_high() == std::numeric_limits<double>::infinity() );
	CHECK( domain.describe() == "notable" );
	CHECK_FALSE( value_domain().is_notable() );
	CHECK_FALSE( value_domain(-1.0, 1.0).is_notable() );
}

TEST_CASE(
	"intersect should keep a notable domain notable inside an interval",
	"[value_domain][cpu]"
)
{
	const auto notable = value_domain::make_notable();
	const value_domain interval(-1.0, 8.0);

	const auto narrowed = notable.intersect(interval);
	const auto reversed = interval.intersect(notable);
	const auto twice = narrowed.intersect(value_domain(0.0, 100.0));

	CHECK( narrowed.is_notable() );
	CHECK( narrowed.get_low() == -1.0 );
	CHECK( narrowed.get_high() == 8.0 );
	CHECK( narrowed.describe() == "notable in [-1, 8]" );
	CHECK( reversed.is_notable() );
	CHECK( reversed.get_high() == 8.0 );
	CHECK( twice.is_notable() );
	CHECK( twice.get_low() == 0.0 );
	CHECK( twice.get_high() == 8.0 );
	CHECK( notable.intersect(value_domain()).is_notable() );
	CHECK( value_domain().intersect(notable).is_notable() );
}

TEST_CASE(
	"make_whole_numbers should give the whole numbers of an interval",
	"[value_domain][cpu]"
)
{
	const auto domain = value_domain::make_whole_numbers(-2.5, 3.0);

	CHECK( domain.is_whole() );
	CHECK_FALSE( domain.is_notable() );
	CHECK_FALSE( domain.is_automatic() );
	CHECK( domain.get_low() == -2.5 );
	CHECK( domain.get_high() == 3.0 );
	CHECK( domain.describe() == "whole in [-2.5, 3]" );
	CHECK_FALSE( value_domain(-1.0, 1.0).is_whole() );
	CHECK_FALSE( value_domain().is_whole() );
	CHECK( domain.intersect(value_domain(0.0, 8.0)).is_whole() );
	CHECK( value_domain(0.0, 8.0).intersect(domain).is_whole() );
	CHECK( domain.intersect(value_domain(0.0, 8.0)).get_low() == 0.0 );
	CHECK_THROWS_AS(
		value_domain::make_whole_numbers(0.25, 0.75),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		value_domain::make_whole_numbers(
			0.0,
			std::numeric_limits<double>::infinity()
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"make_signs should give the whole numbers of [-1, 1] but zero",
	"[value_domain][cpu]"
)
{
	const auto domain = value_domain::make_signs();

	CHECK( domain.is_nonzero() );
	CHECK( domain.is_whole() );
	CHECK( domain.get_low() == -1.0 );
	CHECK( domain.get_high() == 1.0 );
	CHECK( domain.describe() == "nonzero whole in [-1, 1]" );
	CHECK_FALSE( value_domain::make_whole_numbers(-1.0, 1.0).is_nonzero() );
	CHECK_FALSE( value_domain().is_nonzero() );
	CHECK( domain.intersect(value_domain(0.0, 8.0)).is_nonzero() );
	CHECK( value_domain(0.0, 8.0).intersect(domain).is_nonzero() );
}
