// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "value_drawer.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rexlib;
using rexlib::cuda::value_domain;
using rexlib::cuda::value_drawer;

namespace
{

template <typename T>
std::vector<T> read_values(const array &values)
{
	const auto &descriptor = values.get_descriptor();
	const auto size =
		descriptor.get_layout().compute_element_count() *
		get_size(descriptor.get_data_type());
	std::vector<T> result(size / sizeof(T));
	if (size != 0)
	{
		std::memcpy(
			result.data(),
			get_host_data(const_array_ref(values)),
			size
		);
	}

	return result;
}

array draw(
	std::uint64_t seed,
	numerical_type type,
	const std::vector<std::size_t> &extents,
	const value_domain &domain,
	const execution_context &context
)
{
	value_drawer drawer(seed);
	return drawer.draw(type, make_span(extents), domain, context);
}

template <typename T>
bool are_distinct(const std::vector<T> &values)
{
	return std::set<T>(values.begin(), values.end()).size() == values.size();
}

} // anonymous namespace

TEST_CASE(
	"value_drawer should draw the same values from the same seed",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto &context = fixture.get_cpu_context();

	const auto first = read_values<std::int32_t>(
		draw(1, numerical_type::int32, { 64 }, value_domain(), context)
	);
	const auto again = read_values<std::int32_t>(
		draw(1, numerical_type::int32, { 64 }, value_domain(), context)
	);
	const auto other = read_values<std::int32_t>(
		draw(2, numerical_type::int32, { 64 }, value_domain(), context)
	);

	CHECK( first == again );
	CHECK( first != other );
}

TEST_CASE(
	"value_drawer should give an array of the type and extents asked for",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const std::vector<std::size_t> extents = { 2, 0, 3 };

	const auto values = draw(
		3,
		numerical_type::float16,
		extents,
		value_domain(),
		fixture.get_cpu_context()
	);

	const auto &descriptor = values.get_descriptor();
	CHECK( descriptor.get_data_type() == numerical_type::float16 );
	CHECK( descriptor.get_layout().extents_equal(make_span(extents)) );
}

TEST_CASE(
	"value_drawer should draw distinct integers around zero by default",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto values = read_values<std::int32_t>(
		draw(
			4,
			numerical_type::int32,
			{ 10, 10 },
			value_domain(),
			fixture.get_cpu_context()
		)
	);

	CHECK( are_distinct(values) );
	CHECK( *std::min_element(values.begin(), values.end()) >= -50 );
	CHECK( *std::max_element(values.begin(), values.end()) <= 50 );
	CHECK( *std::min_element(values.begin(), values.end()) < 0 );
}

TEST_CASE(
	"value_drawer should draw every integer of a domain that holds just "
	"enough",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	auto values = read_values<std::int16_t>(
		draw(
			5,
			numerical_type::int16,
			{ 7 },
			value_domain(2.5, 9.0),
			fixture.get_cpu_context()
		)
	);
	std::sort(values.begin(), values.end());

	CHECK( values == std::vector<std::int16_t>{ 3, 4, 5, 6, 7, 8, 9 } );
}

TEST_CASE(
	"value_drawer should keep a domain to the range of the type",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto values = read_values<std::uint8_t>(
		draw(
			6,
			numerical_type::uint8,
			{ 200 },
			value_domain(-5.0, 300.0),
			fixture.get_cpu_context()
		)
	);

	CHECK( are_distinct(values) );
}

TEST_CASE(
	"value_drawer should draw unsigned 64 bit integers over their range",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto values = read_values<std::uint64_t>(
		draw(
			7,
			numerical_type::uint64,
			{ 1000 },
			value_domain::make_type_range(numerical_type::uint64),
			fixture.get_cpu_context()
		)
	);

	CHECK( are_distinct(values) );
	CHECK(
		*std::max_element(values.begin(), values.end()) >
		std::numeric_limits<std::uint64_t>::max() / 2
	);
}

TEST_CASE(
	"value_drawer should draw booleans as false and true",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto values = read_values<std::uint8_t>(
		draw(
			8,
			numerical_type::boolean,
			{ 50 },
			value_domain(),
			fixture.get_cpu_context()
		)
	);

	CHECK( std::set<std::uint8_t>(values.begin(), values.end()) ==
		std::set<std::uint8_t>{ 0, 1 } );
}

TEST_CASE(
	"value_drawer should draw distinct reals in the domain",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto automatic = read_values<float>(
		draw(
			9,
			numerical_type::float32,
			{ 1000 },
			value_domain(),
			fixture.get_cpu_context()
		)
	);
	const auto bounded = read_values<double>(
		draw(
			10,
			numerical_type::float64,
			{ 16 },
			value_domain(1.0, 2.0),
			fixture.get_cpu_context()
		)
	);

	CHECK( are_distinct(automatic) );
	CHECK( *std::min_element(automatic.begin(), automatic.end()) >= -8.0F );
	CHECK( *std::max_element(automatic.begin(), automatic.end()) <= 8.0F );
	CHECK( are_distinct(bounded) );
	CHECK( *std::min_element(bounded.begin(), bounded.end()) >= 1.0 );
	CHECK( *std::max_element(bounded.begin(), bounded.end()) <= 2.0 );
	CHECK_FALSE( std::is_sorted(bounded.begin(), bounded.end()) );
}

TEST_CASE(
	"value_drawer should draw both parts of complex values",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto values = read_values<float16_t>(
		draw(
			11,
			numerical_type::complex_float16,
			{ 20 },
			value_domain(-1.0, 1.0),
			fixture.get_cpu_context()
		)
	);

	REQUIRE( values.size() == 40 );
	std::set<float> real_parts;
	std::set<float> imaginary_parts;
	for (std::size_t i = 0; i < values.size(); i += 2)
	{
		real_parts.insert(static_cast<float>(values[i]));
		imaginary_parts.insert(static_cast<float>(values[i + 1]));
	}
	CHECK( real_parts.size() == 20 );
	CHECK( imaginary_parts.size() == 20 );
	CHECK( *real_parts.begin() >= -1.0F );
	CHECK( *imaginary_parts.rbegin() <= 1.0F );
}

TEST_CASE(
	"value_drawer should reject a domain that holds no integer",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	CHECK_THROWS_AS(
		draw(
			12,
			numerical_type::int32,
			{ 4 },
			value_domain(0.25, 0.75),
			fixture.get_cpu_context()
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"value_drawer should hand out the notable values of a type in their "
	"order, over and over",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto values = read_values<std::int16_t>(
		draw(
			13,
			numerical_type::int16,
			{ 7 },
			value_domain::make_notable(),
			fixture.get_cpu_context()
		)
	);
	const auto other_seed = read_values<std::int16_t>(
		draw(
			14,
			numerical_type::int16,
			{ 7 },
			value_domain::make_notable(),
			fixture.get_cpu_context()
		)
	);

	CHECK(
		values ==
		std::vector<std::int16_t>{ -32768, -1, 0, 1, 32767, -32768, -1 }
	);
	CHECK( other_seed == values );
}

TEST_CASE(
	"value_drawer should give the bounds of 64 bit integers exactly",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto signed_values = read_values<std::int64_t>(
		draw(
			15,
			numerical_type::int64,
			{ 5 },
			value_domain::make_notable(),
			fixture.get_cpu_context()
		)
	);
	const auto unsigned_values = read_values<std::uint64_t>(
		draw(
			15,
			numerical_type::uint64,
			{ 3 },
			value_domain::make_notable(),
			fixture.get_cpu_context()
		)
	);

	CHECK(
		signed_values ==
		std::vector<std::int64_t>{
			std::numeric_limits<std::int64_t>::lowest(),
			-1,
			0,
			1,
			std::numeric_limits<std::int64_t>::max(),
		}
	);
	CHECK(
		unsigned_values ==
		std::vector<std::uint64_t>{
			0, 1, std::numeric_limits<std::uint64_t>::max()
		}
	);
}

TEST_CASE(
	"value_drawer should give the notable values of a floating point type",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	const auto values = read_values<float>(
		draw(
			16,
			numerical_type::float32,
			{ 13 },
			value_domain::make_notable(),
			fixture.get_cpu_context()
		)
	);
	const auto halves = read_values<std::uint16_t>(
		draw(
			16,
			numerical_type::float16,
			{ 13 },
			value_domain::make_notable(),
			fixture.get_cpu_context()
		)
	);

	REQUIRE( values.size() == 13 );
	CHECK( values[0] == -std::numeric_limits<float>::infinity() );
	CHECK( values[1] == -std::numeric_limits<float>::max() );
	CHECK( values[4] == -std::numeric_limits<float>::denorm_min() );
	CHECK( (values[5] == 0.0F && std::signbit(values[5])) );
	CHECK( (values[6] == 0.0F && !std::signbit(values[6])) );
	CHECK( values[8] == std::numeric_limits<float>::min() );
	CHECK( std::isnan(values[12]) );
	REQUIRE( halves.size() == 13 );
	// Minus infinity, the smallest subnormal value, the smallest normal one
	// and the largest finite one, in half precision.
	CHECK( halves[0] == 0xFC00U );
	CHECK( halves[7] == 0x0001U );
	CHECK( halves[8] == 0x0400U );
	CHECK( halves[10] == 0x7BFFU );
}

TEST_CASE(
	"value_drawer should pair every notable value of the parts of a "
	"complex type",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto domain =
		value_domain::make_notable().intersect(value_domain(0.0, 1.0));

	const auto values = read_values<float>(
		draw(
			17,
			numerical_type::complex_float32,
			{ 9 },
			domain,
			fixture.get_cpu_context()
		)
	);

	// The parts take -0, 0 and 1; the imaginary one varies fastest.
	REQUIRE( values.size() == 18 );
	std::set<std::pair<std::uint32_t, std::uint32_t>> pairs;
	for (std::size_t i = 0; i < values.size(); i += 2)
	{
		std::uint32_t real = 0;
		std::uint32_t imaginary = 0;
		std::memcpy(&real, &values[i], sizeof(real));
		std::memcpy(&imaginary, &values[i + 1], sizeof(imaginary));
		pairs.emplace(real, imaginary);
	}
	CHECK( pairs.size() == 9 );
	CHECK( std::signbit(values[0]) );
	CHECK( std::signbit(values[1]) );
	CHECK( (std::signbit(values[2]) && !std::signbit(values[3])) );
	CHECK( values[5] == 1.0F );
	CHECK( values[16] == 1.0F );
	CHECK( values[17] == 1.0F );
}

TEST_CASE(
	"value_drawer should reject a notable domain that holds no value",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;

	CHECK_THROWS_AS(
		draw(
			18,
			numerical_type::uint8,
			{ 4 },
			value_domain::make_notable().intersect(value_domain(2.0, 100.0)),
			fixture.get_cpu_context()
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"value_drawer should draw whole floating point values from a whole "
	"domain",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto domain = value_domain::make_whole_numbers(-3.5, 4.0);

	const auto reals = read_values<float>(
		draw(
			9,
			numerical_type::float32,
			{ 1000 },
			domain,
			fixture.get_cpu_context()
		)
	);
	const auto parts = read_values<double>(
		draw(
			9,
			numerical_type::complex_float64,
			{ 1000 },
			domain,
			fixture.get_cpu_context()
		)
	);

	std::set<double> seen;
	for (const auto value : reals)
	{
		CHECK( value == std::round(value) );
		seen.insert(value);
	}
	for (const auto value : parts)
	{
		CHECK( value == std::round(value) );
		CHECK( value >= -3.0 );
		CHECK( value <= 4.0 );
	}
	CHECK( *seen.begin() == -3.0 );
	CHECK( *seen.rbegin() == 4.0 );
	CHECK( seen.size() == 8 );
}

TEST_CASE(
	"value_drawer should draw both signs and never zero from the signs",
	"[value_drawer][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const auto domain = value_domain::make_signs();

	const auto reals = read_values<float>(
		draw(
			9,
			numerical_type::float32,
			{ 1000 },
			domain,
			fixture.get_cpu_context()
		)
	);
	const auto integers = read_values<std::int8_t>(
		draw(9, numerical_type::int8, { 1000 }, domain, fixture.get_cpu_context())
	);
	const auto unsigned_integers = read_values<std::uint8_t>(
		draw(
			9,
			numerical_type::uint8,
			{ 100 },
			domain,
			fixture.get_cpu_context()
		)
	);

	const std::set<float> seen_reals(reals.begin(), reals.end());
	const std::set<std::int8_t> seen_integers(integers.begin(), integers.end());
	CHECK( seen_reals == std::set<float>{ -1.0F, 1.0F } );
	CHECK( seen_integers == std::set<std::int8_t>{ -1, 1 } );
	for (const auto value : unsigned_integers)
	{
		CHECK( value == 1 );
	}
}
