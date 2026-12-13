// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "comparison_report.hpp"
#include "tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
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
	"comparison_report should take an infinity as the value after the "
	"largest finite one under a bound",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto largest = std::numeric_limits<float>::max();
	const auto second_largest = std::nextafter(largest, 0.0F);
	const std::vector<float> expected = {
		infinity,
		largest,
		second_largest,
		-largest,
	};
	const std::vector<float> actual = {
		infinity,
		infinity,
		infinity,
		-infinity,
	};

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

	CHECK( within_one.get_difference_count() == 1 );
	CHECK( within_one.get_worst_ulps() == 2 );
	CHECK( contains(within_one.describe(), "view element 2") );
	CHECK( within_two.agrees() );
	CHECK( within_two.get_greatest_distance() == 2.0 );
}

TEST_CASE(
	"comparison_report should not match an infinity with a finite value "
	"when exact, nor with the other infinity under a bound",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto largest = std::numeric_limits<float>::max();
	const std::vector<float> expected = { infinity, largest, infinity };
	const std::vector<float> actual = { infinity, infinity, -infinity };

	const auto exact = compare_all(
		numerical_type::float32,
		tolerance(),
		expected,
		actual
	);
	const auto within_many = compare_all(
		numerical_type::float32,
		tolerance::make_within_ulps(1000),
		expected,
		actual
	);

	CHECK( exact.get_difference_count() == 2 );
	CHECK( within_many.get_difference_count() == 1 );
	CHECK( contains(within_many.describe(), "view element 2") );
}

TEST_CASE(
	"comparison_report should take half precision infinity as the value "
	"after the largest finite one",
	"[comparison_report][cpu]"
)
{
	// 0x7bff is the largest finite value and 0x7c00 infinity.
	const std::vector<std::uint16_t> expected = { 0x7bff, 0x7bfe };
	const std::vector<std::uint16_t> actual = { 0x7c00, 0x7c00 };

	const auto report = compare_all(
		numerical_type::float16,
		tolerance::make_within_ulps(1),
		expected,
		actual
	);

	CHECK( report.get_difference_count() == 1 );
	CHECK( report.get_worst_ulps() == 2 );
}

TEST_CASE(
	"comparison_report should match infinities of either sign beside a "
	"NaN part under a bound",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const std::vector<float> expected = {
		infinity, nan,
		nan, -infinity,
	};
	const std::vector<float> actual = {
		-infinity, nan,
		nan, infinity,
	};

	const auto exact = compare(
		numerical_type::complex_float32,
		tolerance(),
		expected,
		actual,
		list_all(2)
	);
	const auto within_ulps = compare(
		numerical_type::complex_float32,
		tolerance::make_within_ulps(0),
		expected,
		actual,
		list_all(2)
	);
	const auto within_modulus = compare(
		numerical_type::complex_float32,
		tolerance::make_within_modulus(1),
		expected,
		actual,
		list_all(2)
	);

	CHECK( exact.get_difference_count() == 2 );
	CHECK( within_ulps.agrees() );
	CHECK( within_modulus.agrees() );
}

TEST_CASE(
	"comparison_report should not match an infinity beside a NaN part "
	"with another class of element",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const std::vector<float> expected = {
		infinity, nan,
		infinity, nan,
		infinity, nan,
		infinity, 0.0F,
	};
	const std::vector<float> actual = {
		nan, infinity,
		nan, nan,
		-1.0F, nan,
		-infinity, 0.0F,
	};

	const auto report = compare(
		numerical_type::complex_float32,
		tolerance::make_within_modulus(1000),
		expected,
		actual,
		list_all(4)
	);

	CHECK( report.get_difference_count() == 4 );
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
	"comparison_report should take a complex element whole under a bound "
	"relative to the modulus",
	"[comparison_report][cpu]"
)
{
	// The real part lost every digit to a cancellation: it is millions of
	// units in the last place away and less than an epsilon of the modulus.
	const std::vector<float> expected = { 1.0e-7F, 1.0F };
	const std::vector<float> actual = { 2.0e-7F, 1.0F };

	const auto by_parts = compare(
		numerical_type::complex_float32,
		tolerance::make_within_ulps(1000),
		expected,
		actual,
		list_all(1)
	);
	const auto whole = compare(
		numerical_type::complex_float32,
		tolerance::make_within_modulus(1),
		expected,
		actual,
		list_all(1)
	);

	CHECK_FALSE( by_parts.agrees() );
	CHECK( whole.agrees() );
	CHECK( whole.get_greatest_distance() > 0.83 );
	CHECK( whole.get_greatest_distance() < 0.85 );
}

TEST_CASE(
	"comparison_report should report the epsilons of the modulus two "
	"elements are apart",
	"[comparison_report][cpu]"
)
{
	const auto epsilon = std::numeric_limits<double>::epsilon();
	const std::vector<double> expected = { 4.0, 0.0, 0.0, -4.0 };
	const std::vector<double> actual = {
		4.0 + 4.0 * epsilon, 0.0, 0.0, -4.0 - 16.0 * epsilon
	};

	const auto within_one = compare(
		numerical_type::complex_float64,
		tolerance::make_within_modulus(1),
		expected,
		actual,
		list_all(2)
	);
	const auto within_four = compare(
		numerical_type::complex_float64,
		tolerance::make_within_modulus(4),
		expected,
		actual,
		list_all(2)
	);

	CHECK( within_one.get_difference_count() == 1 );
	CHECK( within_one.get_greatest_distance() == 4.0 );
	CHECK( within_one.get_worst_ulps() == 0 );
	CHECK( contains(within_one.describe(), "view element 1: expected") );
	CHECK(
		contains(within_one.describe(), ", 4 epsilons of the modulus apart")
	);
	CHECK(
		contains(within_one.describe(), "the worst by 4 epsilons of the modulus")
	);
	CHECK( within_four.agrees() );
	CHECK( within_four.get_greatest_distance() == 4.0 );
}

TEST_CASE(
	"comparison_report should take the modulus of a real element as its "
	"magnitude",
	"[comparison_report][cpu]"
)
{
	const std::vector<float> expected = { -8.0F };
	const std::vector<float> actual = { std::nextafter(-8.0F, -9.0F) };

	const auto report = compare_all(
		numerical_type::float32,
		tolerance::make_within_modulus(1),
		expected,
		actual
	);

	CHECK( report.agrees() );
	CHECK( report.get_greatest_distance() == 1.0 );
}

TEST_CASE(
	"comparison_report should keep a bound relative to the modulus among "
	"subnormal values",
	"[comparison_report][cpu]"
)
{
	const auto smallest = std::numeric_limits<float>::denorm_min();
	const std::vector<float> expected = { 0.0F, 0.0F, 0.0F, 0.0F };
	const std::vector<float> actual = { -0.0F, smallest, 0.0F, 0.0F };
	const std::vector<float> further = { 3.0F * smallest, 0.0F, 0.0F, 0.0F };

	const auto within_one = compare(
		numerical_type::complex_float32,
		tolerance::make_within_modulus(1),
		expected,
		actual,
		list_all(2)
	);
	const auto within_two = compare(
		numerical_type::complex_float32,
		tolerance::make_within_modulus(2),
		expected,
		further,
		list_all(2)
	);

	// The modulus of the expected element counts as the smallest normal
	// value, an epsilon of which is the smallest subnormal one.
	CHECK( within_one.agrees() );
	CHECK( within_one.get_greatest_distance() == 1.0 );
	CHECK( within_two.get_difference_count() == 1 );
	CHECK( within_two.get_greatest_distance() == 3.0 );
}

TEST_CASE(
	"comparison_report should measure the modulus near the largest finite "
	"value",
	"[comparison_report][cpu]"
)
{
	const auto largest = std::numeric_limits<double>::max();
	const std::vector<double> expected = { largest, -largest };
	const std::vector<double> actual = {
		std::nextafter(largest, 0.0), -largest
	};
	const std::vector<double> opposite = { -largest, largest };

	const auto near = compare(
		numerical_type::complex_float64,
		tolerance::make_within_modulus(1),
		expected,
		actual,
		list_all(1)
	);
	const auto far = compare(
		numerical_type::complex_float64,
		tolerance::make_within_modulus(1),
		expected,
		opposite,
		list_all(1)
	);

	CHECK( near.agrees() );
	CHECK( near.get_greatest_distance() > 0.35 );
	CHECK( near.get_greatest_distance() < 0.36 );
	CHECK_FALSE( far.agrees() );
	CHECK( std::isfinite(far.get_greatest_distance()) );
}

TEST_CASE(
	"comparison_report should measure the modulus in half precision",
	"[comparison_report][cpu]"
)
{
	// 1 and the second half precision value above it, with no imaginary
	// part.
	const std::vector<std::uint16_t> expected = { 0x3C00U, 0x0000U };
	const std::vector<std::uint16_t> actual = { 0x3C02U, 0x0000U };

	const auto report = compare(
		numerical_type::complex_float16,
		tolerance::make_within_modulus(1),
		expected,
		actual,
		list_all(1)
	);

	CHECK_FALSE( report.agrees() );
	CHECK( report.get_greatest_distance() == 2.0 );
}

TEST_CASE(
	"comparison_report should match by class an element with a part that "
	"is not finite, under a bound relative to the modulus",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const std::vector<float> expected = {
		infinity, nan,
		infinity, 0.0F,
		infinity, 1.0F,
		1.0F, 0.0F,
	};
	const std::vector<float> actual = {
		infinity, -nan,
		-infinity, 0.0F,
		infinity, std::nextafter(1.0F, 2.0F),
		nan, 0.0F,
	};

	const auto same = compare(
		numerical_type::complex_float32,
		tolerance::make_within_modulus(1000),
		expected,
		expected,
		list_all(4)
	);
	const auto report = compare(
		numerical_type::complex_float32,
		tolerance::make_within_modulus(1000),
		expected,
		actual,
		list_all(4)
	);

	CHECK( same.agrees() );
	CHECK( report.get_difference_count() == 3 );
	CHECK( contains(report.describe(), "view element 1") );
	CHECK( contains(report.describe(), "view element 2") );
	CHECK( contains(report.describe(), "view element 3") );
}

TEST_CASE(
	"comparison_report should give the greatest distance in units in the "
	"last place of elements that agree",
	"[comparison_report][cpu]"
)
{
	const std::vector<float> expected = { 1.0F, 2.0F, 77.0F };
	const std::vector<float> actual = {
		std::nextafter(1.0F, 2.0F),
		std::nextafter(std::nextafter(2.0F, 3.0F), 3.0F),
		77.0F,
	};

	const auto report = compare_all(
		numerical_type::float32,
		tolerance::make_within_ulps(5),
		expected,
		actual
	);
	const auto integers = compare_all(
		numerical_type::int32,
		tolerance::make_within_modulus(1),
		std::vector<std::int32_t>{ 1, 2 },
		std::vector<std::int32_t>{ 1, 3 }
	);

	CHECK( report.agrees() );
	CHECK( report.get_greatest_distance() == 2.0 );
	CHECK( integers.get_difference_count() == 1 );
	CHECK( integers.get_greatest_distance() == 0.0 );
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

TEST_CASE(
	"comparison_report should compare elements near zero under a bound "
	"relative to a magnitude",
	"[comparison_report][cpu]"
)
{
	// A sum of terms of magnitude 4 that cancel: the two results are an
	// epsilon of the terms apart, and any number of their own.
	const auto epsilon = std::numeric_limits<double>::epsilon();
	const std::vector<double> expected = { 0.0, 1.0 };
	const std::vector<double> actual = { -4.0 * epsilon, 1.0 + 8.0 * epsilon };

	const auto by_modulus = compare_all(
		numerical_type::float64,
		tolerance::make_within_modulus(1000),
		expected,
		actual
	);
	const auto within_one = compare_all(
		numerical_type::float64,
		tolerance::make_within_magnitude(1, 4.0),
		expected,
		actual
	);
	const auto within_two = compare_all(
		numerical_type::float64,
		tolerance::make_within_magnitude(2, 4.0),
		expected,
		actual
	);

	CHECK( by_modulus.get_difference_count() == 1 );
	CHECK( within_one.get_difference_count() == 1 );
	CHECK( within_one.get_greatest_distance() == 2.0 );
	CHECK( within_one.get_worst_ulps() == 0 );
	CHECK( contains(within_one.describe(), "view element 1: expected") );
	CHECK( contains(within_one.describe(), ", 2 epsilons of 4 apart") );
	CHECK( contains(within_one.describe(), "the worst by 2 epsilons of 4") );
	CHECK( within_two.agrees() );
	CHECK( within_two.get_greatest_distance() == 2.0 );
}

TEST_CASE(
	"comparison_report should take the epsilon of the parts and the "
	"modulus of the difference under a bound relative to a magnitude",
	"[comparison_report][cpu]"
)
{
	// The difference has parts of 3 and 4 epsilons of the magnitude, so a
	// modulus of 5.
	const auto epsilon = std::numeric_limits<float>::epsilon();
	const std::vector<float> expected = { 0.0F, 2.0F };
	const std::vector<float> actual = {
		6.0F * epsilon, 2.0F + 8.0F * epsilon
	};

	const auto within_four = compare(
		numerical_type::complex_float32,
		tolerance::make_within_magnitude(4, 2.0),
		expected,
		actual,
		list_all(1)
	);
	const auto within_five = compare(
		numerical_type::complex_float32,
		tolerance::make_within_magnitude(5, 2.0),
		expected,
		actual,
		list_all(1)
	);

	CHECK_FALSE( within_four.agrees() );
	CHECK( within_four.get_greatest_distance() == 5.0 );
	CHECK( within_five.agrees() );
}

TEST_CASE(
	"comparison_report should match by class an element with a part that "
	"is not finite, under a bound relative to a magnitude",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const std::vector<float> expected = { infinity, nan, 1.0F };
	const std::vector<float> actual = {
		infinity, nan, std::nextafter(1.0F, 2.0F)
	};
	const std::vector<float> other = { -infinity, 1.0F, 1.0F };

	const auto report = compare_all(
		numerical_type::float32,
		tolerance::make_within_magnitude(1, 1.0),
		expected,
		actual
	);
	const auto differing = compare_all(
		numerical_type::float32,
		tolerance::make_within_magnitude(1000, 1.0),
		expected,
		other
	);

	CHECK( report.agrees() );
	CHECK( differing.get_difference_count() == 2 );
}

TEST_CASE(
	"comparison_report should compare integers exactly under a bound "
	"relative to a magnitude",
	"[comparison_report][cpu]"
)
{
	const std::vector<std::int32_t> expected = { 1, 2 };
	const std::vector<std::int32_t> actual = { 1, 3 };

	const auto report = compare_all(
		numerical_type::int32,
		tolerance::make_within_magnitude(1000, 1000.0),
		expected,
		actual
	);

	CHECK( report.get_difference_count() == 1 );
}

namespace
{

/// A bound on the distance of each element whose function is never called:
/// a report takes the distances already worked out.
tolerance make_within_distances()
{
	return tolerance::make_within_distances(
		[] (span<const const_array_ref>)
		{
			return std::vector<double>();
		}
	);
}

template <typename T>
comparison_report compare_within(
	numerical_type type,
	const std::vector<T> &expected,
	const std::vector<T> &actual,
	const std::vector<double> &distances,
	const tolerance &bound = make_within_distances()
)
{
	const auto expected_bytes = to_bytes(expected);
	const auto actual_bytes = to_bytes(actual);
	const auto positions = list_all(distances.size());
	return comparison_report(
		type,
		bound,
		make_span(expected_bytes),
		make_span(actual_bytes),
		make_span(positions),
		make_span(distances)
	);
}

} // anonymous namespace

TEST_CASE(
	"comparison_report should compare each element to its own distance "
	"under a bound on the distance of each element",
	"[comparison_report][cpu]"
)
{
	const std::vector<double> expected = { 1.0, 1.0, 1.0 };
	const std::vector<double> actual = { 1.25, 1.5, 1.5 };

	const auto report = compare_within(
		numerical_type::float64,
		expected,
		actual,
		{ 0.5, 1.0, 0.25 }
	);

	CHECK( report.get_difference_count() == 1 );
	CHECK( report.get_greatest_distance() == 2.0 );
	CHECK( contains(report.describe(), "view element 2: expected") );
	CHECK( contains(report.describe(), ", 2 of the distance allowed apart") );
	CHECK( contains(report.describe(), "the worst by 2 of the distance") );
}

TEST_CASE(
	"comparison_report should compare bits at a distance of 0 and let "
	"anything agree at an infinite one",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const std::vector<float> expected = { 0.0F, 1.0F, 3.0F };
	const std::vector<float> actual = { -0.0F, 1.0F, infinity };

	const auto report = compare_within(
		numerical_type::float32,
		expected,
		actual,
		{ 0.0, 0.0, infinity }
	);

	CHECK( report.get_difference_count() == 1 );
	CHECK( contains(report.describe(), "view element 0: expected") );
}

TEST_CASE(
	"comparison_report should bound each part of a complex element on its "
	"own, and compare parts that are not finite as within 0 ULP",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	// Parts 0.75 apart agree within 1 even though the modulus of the
	// difference is above it; a NaN agrees with a NaN beside a finite part
	// that moved, and an infinity only with itself.
	const std::vector<float> expected = {
		1.0F, 1.0F, nan, 2.0F, infinity, 0.0F,
	};
	const std::vector<float> actual = {
		1.75F, 0.25F, nan, 2.5F, -infinity, 0.0F,
	};

	const auto report = compare_within(
		numerical_type::complex_float32,
		expected,
		actual,
		{ 1.0, 1.0, 1.0 }
	);

	CHECK( report.get_difference_count() == 1 );
	CHECK( contains(report.describe(), "view element 2: expected") );
	CHECK( report.get_greatest_distance() == 0.75 );
}

TEST_CASE(
	"comparison_report should compare integers exactly under a bound on "
	"the distance of each element",
	"[comparison_report][cpu]"
)
{
	const auto report = compare_within<std::int32_t>(
		numerical_type::int32,
		{ 1, 2 },
		{ 1, 3 },
		{ 10.0, 10.0 }
	);

	CHECK( report.get_difference_count() == 1 );
}

TEST_CASE(
	"comparison_report should refuse distances that are not one per "
	"element of the view under a bound on the distance of each element",
	"[comparison_report][cpu]"
)
{
	const std::vector<double> values = { 1.0, 2.0 };
	const std::vector<double> one = { 1.0 };

	const auto bytes = to_bytes(values);
	const auto positions = list_all(2);
	CHECK_THROWS_AS(
		comparison_report(
			numerical_type::float64,
			make_within_distances(),
			make_span(bytes),
			make_span(bytes),
			make_span(positions),
			make_span(one)
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		comparison_report(
			numerical_type::float64,
			tolerance(),
			make_span(bytes),
			make_span(bytes),
			make_span(positions),
			make_span(one)
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"comparison_report should match zeros of either sign, and elements "
	"that each have a part that is not finite, where the special values "
	"are unspecified",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<float>::infinity();
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	// Each element against the other: a zero part of either sign, two
	// non-finite elements of different classes, a finite element against
	// an infinite one, and a NaN beside a finite part against a finite
	// element.
	const std::vector<float> expected = {
		0.0F, -0.0F, nan, nan, 1.0F, 2.0F, nan, 2.0F,
	};
	const std::vector<float> actual = {
		-0.0F, 0.0F, infinity, -infinity, infinity, 2.0F, 1.0F, 2.0F,
	};

	const auto unspecified = compare_within(
		numerical_type::complex_float32,
		expected,
		actual,
		{ 0.0, 0.0, 0.0, 0.0 },
		make_within_distances().with_unspecified_special_values()
	);
	const auto specified = compare_within(
		numerical_type::complex_float32,
		expected,
		actual,
		{ 0.0, 0.0, 0.0, 0.0 }
	);

	CHECK( unspecified.get_difference_count() == 2 );
	CHECK( contains(unspecified.describe(), "view element 2: expected") );
	CHECK( contains(unspecified.describe(), "view element 3: expected") );
	CHECK( specified.get_difference_count() == 4 );
}

TEST_CASE(
	"comparison_report should compare zeros of either sign alike under a "
	"bound in units in the last place where the special values are "
	"unspecified, and outside the view exactly",
	"[comparison_report][cpu]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const std::vector<double> expected = { 1.0, nan, 0.0, nan };
	const std::vector<double> actual = { 1.0, infinity, -0.0, infinity };
	const auto bound =
		tolerance::make_within_ulps(1).with_unspecified_special_values();

	const auto in_view = compare_all(
		numerical_type::float64,
		bound,
		expected,
		actual
	);
	const auto outside = compare(
		numerical_type::float64,
		bound,
		expected,
		actual,
		{ 0, 1 }
	);

	CHECK( in_view.agrees() );
	CHECK( outside.get_difference_count() == 2 );
	CHECK( contains(outside.describe(), "outside the view, base element 2") );
}
