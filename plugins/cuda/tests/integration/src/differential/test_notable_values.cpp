// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "notable_values.hpp"
#include "value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::count_notable_values;
using rexlib::cuda::list_notable_integers;
using rexlib::cuda::list_notable_reals;
using rexlib::cuda::value_domain;

namespace
{

std::uint64_t to_bits(std::int64_t value)
{
	return static_cast<std::uint64_t>(value);
}

} // anonymous namespace

TEST_CASE(
	"list_notable_integers should give the bounds of a signed type around "
	"-1, 0 and 1",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();

	const auto bytes = list_notable_integers(numerical_type::int8, notable);
	const auto words = list_notable_integers(numerical_type::int64, notable);

	CHECK(
		bytes ==
		std::vector<std::uint64_t>{
			to_bits(-128), to_bits(-1), 0, 1, 127
		}
	);
	CHECK(
		words ==
		std::vector<std::uint64_t>{
			to_bits(std::numeric_limits<std::int64_t>::lowest()),
			to_bits(-1),
			0,
			1,
			to_bits(std::numeric_limits<std::int64_t>::max()),
		}
	);
}

TEST_CASE(
	"list_notable_integers should give 0, 1 and the highest value of an "
	"unsigned type",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();

	CHECK(
		list_notable_integers(numerical_type::uint16, notable) ==
		std::vector<std::uint64_t>{ 0, 1, 65535 }
	);
	CHECK(
		list_notable_integers(numerical_type::uint64, notable) ==
		std::vector<std::uint64_t>{
			0, 1, std::numeric_limits<std::uint64_t>::max()
		}
	);
	CHECK(
		list_notable_integers(numerical_type::boolean, notable) ==
		std::vector<std::uint64_t>{ 0, 1 }
	);
}

TEST_CASE(
	"list_notable_integers should give a character the values of its "
	"signedness",
	"[notable_values][cpu]"
)
{
	const auto values = list_notable_integers(
		numerical_type::char8,
		value_domain::make_notable()
	);

	CHECK(
		values.size() == (std::numeric_limits<char>::is_signed ? 5U : 3U)
	);
	CHECK(
		values.front() ==
		to_bits(std::numeric_limits<char>::lowest())
	);
	CHECK( values.back() == to_bits(std::numeric_limits<char>::max()) );
}

TEST_CASE(
	"list_notable_integers should compare 64 bit bounds with a domain as "
	"integers",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();
	const auto lowest = std::numeric_limits<std::int64_t>::lowest();
	const auto highest = std::numeric_limits<std::int64_t>::max();
	// The double next to the highest 64 bit integer is one above it.
	const auto two_to_63 = std::ldexp(1.0, 63);

	const auto without_lowest = list_notable_integers(
		numerical_type::int64,
		notable.intersect(value_domain(std::nextafter(-two_to_63, 0.0), 0.0))
	);
	const auto to_highest = list_notable_integers(
		numerical_type::int64,
		notable.intersect(value_domain(1.0, two_to_63))
	);
	const auto below_highest = list_notable_integers(
		numerical_type::int64,
		notable.intersect(value_domain(1.0, std::nextafter(two_to_63, 0.0)))
	);
	const auto unsigned_high = list_notable_integers(
		numerical_type::uint64,
		notable.intersect(value_domain(2.0, 2.0 * two_to_63))
	);

	CHECK( without_lowest == std::vector<std::uint64_t>{ to_bits(-1), 0 } );
	CHECK( to_highest == std::vector<std::uint64_t>{ 1, to_bits(highest) } );
	CHECK( below_highest == std::vector<std::uint64_t>{ 1 } );
	CHECK(
		unsigned_high ==
		std::vector<std::uint64_t>{ std::numeric_limits<std::uint64_t>::max() }
	);
	CHECK(
		list_notable_integers(
			numerical_type::int64,
			notable.intersect(value_domain(-two_to_63, -2.0))
		) ==
		std::vector<std::uint64_t>{ to_bits(lowest) }
	);
}

TEST_CASE(
	"list_notable_integers should leave out what a domain excludes",
	"[notable_values][cpu]"
)
{
	const auto positive =
		value_domain::make_notable().intersect(value_domain(1.0, 1.0e6));

	CHECK(
		list_notable_integers(numerical_type::int16, positive) ==
		std::vector<std::uint64_t>{ 1, 32767 }
	);
	CHECK(
		list_notable_integers(numerical_type::boolean, positive) ==
		std::vector<std::uint64_t>{ 1 }
	);
	CHECK( count_notable_values(numerical_type::int16, positive) == 2 );
}

TEST_CASE(
	"list_notable_reals should give the values where floating point "
	"arithmetic changes regime",
	"[notable_values][cpu]"
)
{
	const auto values = list_notable_reals(
		numerical_type::float32,
		value_domain::make_notable()
	);
	const auto infinity = std::numeric_limits<double>::infinity();
	const double largest = std::numeric_limits<float>::max();
	const double normal = std::numeric_limits<float>::min();
	const double subnormal = std::numeric_limits<float>::denorm_min();

	REQUIRE( values.size() == 13 );
	CHECK( values[0] == -infinity );
	CHECK( values[1] == -largest );
	CHECK( values[2] == -1.0 );
	CHECK( values[3] == -normal );
	CHECK( values[4] == -subnormal );
	CHECK( (values[5] == 0.0 && std::signbit(values[5])) );
	CHECK( (values[6] == 0.0 && !std::signbit(values[6])) );
	CHECK( values[7] == subnormal );
	CHECK( values[8] == normal );
	CHECK( values[9] == 1.0 );
	CHECK( values[10] == largest );
	CHECK( values[11] == infinity );
	CHECK( std::isnan(values[12]) );
}

TEST_CASE(
	"list_notable_reals should give the values of each precision",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();

	const auto halves = list_notable_reals(numerical_type::float16, notable);
	const auto doubles = list_notable_reals(numerical_type::float64, notable);

	REQUIRE( halves.size() == 13 );
	CHECK( halves[7] == std::ldexp(1.0, -24) );
	CHECK( halves[8] == std::ldexp(1.0, -14) );
	CHECK( halves[10] == 65504.0 );
	REQUIRE( doubles.size() == 13 );
	CHECK( doubles[7] == std::numeric_limits<double>::denorm_min() );
	CHECK( doubles[8] == std::numeric_limits<double>::min() );
	CHECK( doubles[10] == std::numeric_limits<double>::max() );
}

TEST_CASE(
	"list_notable_reals should give a NaN only when no interval restricts "
	"the domain",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();
	const auto largest = std::numeric_limits<double>::max();

	const auto finite = list_notable_reals(
		numerical_type::float64,
		notable.intersect(value_domain(-largest, largest))
	);
	const auto positive = list_notable_reals(
		numerical_type::float32,
		notable.intersect(value_domain(1.0, 1.0e10))
	);

	REQUIRE( finite.size() == 10 );
	CHECK( finite.front() == -largest );
	CHECK( finite.back() == largest );
	CHECK( positive == std::vector<double>{ 1.0 } );
}

TEST_CASE(
	"list_notable_reals should give the parts of a complex element the "
	"values of a set class",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();
	const auto infinity = std::numeric_limits<double>::infinity();

	const auto parts =
		list_notable_reals(numerical_type::complex_float32, notable);

	REQUIRE( parts.size() == 7 );
	CHECK( parts[0] == -infinity );
	CHECK( parts[1] == -1.0 );
	CHECK( std::signbit(parts[2]) );
	CHECK( parts[4] == 1.0 );
	CHECK( parts[5] == infinity );
	CHECK( std::isnan(parts[6]) );
	CHECK( count_notable_values(numerical_type::complex_float32, notable) == 49 );
	CHECK(
		count_notable_values(
			numerical_type::complex_float64,
			notable.intersect(value_domain(-1.0, 1.0))
		) == 16
	);
}

TEST_CASE(
	"count_notable_values should count the values of every element type",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();

	CHECK( count_notable_values(numerical_type::boolean, notable) == 2 );
	CHECK( count_notable_values(numerical_type::uint8, notable) == 3 );
	CHECK( count_notable_values(numerical_type::int32, notable) == 5 );
	CHECK( count_notable_values(numerical_type::float16, notable) == 13 );
}

TEST_CASE(
	"the notable values should reject a domain that is not notable or a "
	"type of another kind",
	"[notable_values][cpu]"
)
{
	const auto notable = value_domain::make_notable();

	CHECK_THROWS_AS(
		list_notable_integers(numerical_type::int32, value_domain()),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		list_notable_reals(numerical_type::float32, value_domain(-1.0, 1.0)),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		list_notable_integers(numerical_type::float32, notable),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		list_notable_reals(numerical_type::int32, notable),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		count_notable_values(numerical_type::unknown, notable),
		std::invalid_argument
	);
}
