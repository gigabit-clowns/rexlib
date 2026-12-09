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
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <set>
#include <stdexcept>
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
