// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "comparison_report.hpp"
#include "tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace rexlib;
using rexlib::cuda::comparison_report;
using rexlib::cuda::tolerance;

namespace
{

template <typename T>
std::vector<unsigned char> to_bytes(const std::vector<T> &values)
{
	std::vector<unsigned char> result(values.size() * sizeof(T));
	std::memcpy(result.data(), values.data(), result.size());
	return result;
}

std::vector<std::size_t> list_all(std::size_t count)
{
	std::vector<std::size_t> result(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		result[i] = i;
	}

	return result;
}

template <typename T>
comparison_report compare(
	numerical_type type,
	const tolerance &bound,
	const std::vector<T> &expected,
	const std::vector<T> &actual,
	const std::vector<std::size_t> &positions
)
{
	const auto expected_bytes = to_bytes(expected);
	const auto actual_bytes = to_bytes(actual);
	return comparison_report(
		type,
		bound,
		make_span(expected_bytes),
		make_span(actual_bytes),
		make_span(positions)
	);
}

template <typename T>
comparison_report compare_all(
	numerical_type type,
	const tolerance &bound,
	const std::vector<T> &expected,
	const std::vector<T> &actual
)
{
	return compare(type, bound, expected, actual, list_all(expected.size()));
}

bool contains(const std::string &text, const std::string &part)
{
	return text.find(part) != std::string::npos;
}

} // anonymous namespace

TEST_CASE(
	"comparison_report should agree on equal bases",
	"[comparison_report][cpu]"
)
{
	const std::vector<std::int32_t> values = { 1, -2, 3 };

	const auto report =
		compare_all(numerical_type::int32, tolerance(), values, values);

	CHECK( report.agrees() );
	CHECK( report.get_element_count() == 3 );
	CHECK( report.get_difference_count() == 0 );
	CHECK( report.describe() == "all 3 elements agree" );
}

TEST_CASE(
	"comparison_report should find a flipped bit in an integer",
	"[comparison_report][cpu]"
)
{
	const std::vector<std::int32_t> expected = { 1, 2, 3, 4 };
	const std::vector<std::int32_t> actual = { 1, 2, 7, 4 };

	const auto report = compare_all(
		numerical_type::int32,
		tolerance::make_within_ulps(100),
		expected,
		actual
	);

	CHECK_FALSE( report.agrees() );
	CHECK( report.get_difference_count() == 1 );
	CHECK( contains(report.describe(), "view element 2: expected 3, got 7") );
}

TEST_CASE(
	"comparison_report should compare outside the view exactly",
	"[comparison_report][cpu]"
)
{
	const std::vector<float> expected = { 1.0F, 77.0F, 2.0F, 77.0F };
	const std::vector<float> actual = { 1.0F, 77.00001F, 2.0F, 77.0F };
	// The view reaches the first and the third element, in reverse.
	const std::vector<std::size_t> positions = { 2, 0 };

	const auto report = compare(
		numerical_type::float32,
		tolerance::make_within_ulps(1000),
		expected,
		actual,
		positions
	);

	CHECK( report.get_difference_count() == 1 );
	CHECK( contains(report.describe(), "outside the view, base element 1") );
}

TEST_CASE(
	"comparison_report should give the index in the view of a difference",
	"[comparison_report][cpu]"
)
{
	const std::vector<std::int16_t> expected = { 1, 77, 2 };
	const std::vector<std::int16_t> actual = { 1, 77, 5 };
	const std::vector<std::size_t> positions = { 2, 0 };

	const auto report = compare(
		numerical_type::int16,
		tolerance(),
		expected,
		actual,
		positions
	);

	CHECK( contains(report.describe(), "view element 0: expected 2, got 5") );
}

TEST_CASE(
	"comparison_report should match a NaN with any NaN",
	"[comparison_report][cpu]"
)
{
	const std::vector<std::uint32_t> expected = { 0x7FC00000U, 0x7FC00000U };
	const std::vector<std::uint32_t> actual = { 0xFFC00001U, 0x3F800000U };

	const auto exact =
		compare_all(numerical_type::float32, tolerance(), expected, actual);
	const auto bounded = compare_all(
		numerical_type::float32,
		tolerance::make_within_ulps(1000),
		expected,
		actual
	);

	CHECK( exact.get_difference_count() == 1 );
	CHECK( bounded.get_difference_count() == 1 );
}

TEST_CASE(
	"comparison_report should tell -0 from 0 only when exact",
	"[comparison_report][cpu]"
)
{
	const std::vector<double> expected = { 0.0 };
	const std::vector<double> actual = { -0.0 };

	const auto exact =
		compare_all(numerical_type::float64, tolerance(), expected, actual);
	const auto bounded = compare_all(
		numerical_type::float64,
		tolerance::make_within_ulps(0),
		expected,
		actual
	);

	CHECK_FALSE( exact.agrees() );
	CHECK( bounded.agrees() );
}

TEST_CASE(
	"comparison_report should count the units in the last place across zero",
	"[comparison_report][cpu]"
)
{
	const auto smallest = std::numeric_limits<float>::denorm_min();
	const std::vector<float> expected = { smallest };
	const std::vector<float> actual = { -smallest };

	const auto within_one = compare_all(
		numerical_type::float32,
		tolerance::make_within_ulps(1),
		expected,
		actual
	);
	const auto within_two = compare_all(
		numerical_type::float32,
		tolerance::make_within_ulps(2),
		expected,
		actual
	);

	CHECK_FALSE( within_one.agrees() );
	CHECK( within_one.get_worst_ulps() == 2 );
	CHECK( within_two.agrees() );
}

TEST_CASE(
	"comparison_report should match an infinity only with itself",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto largest = std::numeric_limits<float>::max();
	const std::vector<float> expected = { infinity, infinity };
	const std::vector<float> actual = { infinity, largest };

	const auto report = compare_all(
		numerical_type::float32,
		tolerance::make_within_ulps(1000),
		expected,
		actual
	);

	CHECK( report.get_difference_count() == 1 );
	CHECK( report.get_worst_ulps() == 0 );
}

TEST_CASE(
	"comparison_report should count half precision units in the last place",
	"[comparison_report][cpu]"
)
{
	// 1 and the second half precision value above it.
	const std::vector<std::uint16_t> expected = { 0x3C00U };
	const std::vector<std::uint16_t> actual = { 0x3C02U };

	const auto within_one = compare_all(
		numerical_type::float16,
		tolerance::make_within_ulps(1),
		expected,
		actual
	);
	const auto within_two = compare_all(
		numerical_type::float16,
		tolerance::make_within_ulps(2),
		expected,
		actual
	);

	CHECK_FALSE( within_one.agrees() );
	CHECK( within_one.get_worst_ulps() == 2 );
	CHECK( contains(within_one.describe(), "expected 1 (0x3c00)") );
	CHECK( within_two.agrees() );
}

TEST_CASE(
	"comparison_report should hold every component of a complex value to "
	"the bound",
	"[comparison_report][cpu]"
)
{
	const std::vector<float> expected = { 1.0F, 2.0F };
	const std::vector<float> actual = {
		1.0F,
		std::nextafter(2.0F, 3.0F)
	};

	const auto exact = compare_all(
		numerical_type::complex_float32,
		tolerance(),
		std::vector<double>{ 0.0 },
		std::vector<double>{ 0.0 }
	);
	const auto inexact = compare(
		numerical_type::complex_float32,
		tolerance(),
		expected,
		actual,
		list_all(1)
	);
	const auto bounded = compare(
		numerical_type::complex_float32,
		tolerance::make_within_ulps(1),
		expected,
		actual,
		list_all(1)
	);

	CHECK( exact.agrees() );
	CHECK_FALSE( inexact.agrees() );
	CHECK( bounded.agrees() );
}

TEST_CASE(
	"comparison_report should reject bases that do not match",
	"[comparison_report][cpu]"
)
{
	const std::vector<unsigned char> four(4);
	const std::vector<unsigned char> six(6);
	const std::vector<unsigned char> eight(8);
	const std::vector<std::size_t> inside = { 1 };
	const std::vector<std::size_t> outside = { 2 };

	CHECK_THROWS_AS(
		comparison_report(
			numerical_type::int32,
			tolerance(),
			make_span(four),
			make_span(eight),
			make_span(inside)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		comparison_report(
			numerical_type::int32,
			tolerance(),
			make_span(six),
			make_span(six),
			make_span(inside)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		comparison_report(
			numerical_type::int32,
			tolerance(),
			make_span(eight),
			make_span(eight),
			make_span(outside)
		),
		std::invalid_argument
	);
}
