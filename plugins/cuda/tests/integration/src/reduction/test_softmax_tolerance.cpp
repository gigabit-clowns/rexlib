// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "softmax_tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstdint>
#include <limits>

using namespace rexlib;
using rexlib::cuda::logsumexp_line;
using rexlib::cuda::measure_softmax_distance;

namespace
{

/// A line of finite elements.
logsumexp_line make_line(
	std::uint64_t count,
	double largest,
	double total,
	double spread
)
{
	logsumexp_line line;
	line.count = count;
	line.finite_count = count;
	line.largest = largest;
	line.total = total;
	line.spread = spread;
	return line;
}

/// The line of 3, 2 and 1.
logsumexp_line make_short_line()
{
	return make_line(
		3,
		3.0,
		1.0 + std::exp(-1.0) + std::exp(-2.0),
		std::exp(-1.0) + 2.0 * std::exp(-2.0)
	);
}

} // anonymous namespace

TEST_CASE(
	"measure_softmax_distance should be exact where both sides give a NaN, "
	"zero or one",
	"[softmax_tolerance][cpu]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();
	auto alone = make_line(4, 3.0, 1.0, 0.0);
	alone.finite_count = 1;
	logsumexp_line lowest;
	lowest.count = 2;
	auto not_a_number = make_line(3, 3.0, 2.0, 1.0);
	not_a_number.has_nan = true;
	auto highest = make_line(3, 3.0, 2.0, 1.0);
	highest.has_positive_infinity = true;
	const auto line = make_short_line();

	for (const auto type : {
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64
	})
	{
		CHECK( measure_softmax_distance(type, alone, 3.0) == 0.0 );
		CHECK( measure_softmax_distance(type, alone, -infinity) == 0.0 );
		CHECK( measure_softmax_distance(type, lowest, -infinity) == 0.0 );
		CHECK( measure_softmax_distance(type, not_a_number, 1.0) == 0.0 );
		CHECK( measure_softmax_distance(type, highest, 1.0) == 0.0 );
		CHECK( measure_softmax_distance(type, line, -infinity) == 0.0 );
	}
}

TEST_CASE(
	"measure_softmax_distance should allow the roundings of the quotient "
	"and the error of the divisor",
	"[softmax_tolerance][cpu]"
)
{
	const auto line = make_short_line();
	const auto result = std::exp(-1.0) / line.total;

	const auto single =
		measure_softmax_distance(numerical_type::float32, line, 2.0);
	const auto twice =
		measure_softmax_distance(numerical_type::float64, line, 2.0);
	const auto half =
		measure_softmax_distance(numerical_type::float16, line, 2.0);

	// The exponential, the difference, the division and the divisor in
	// float, on each side.
	const auto single_unit = std::ldexp(1.0, -24);
	CHECK( single >= 2.0 * 7.0 * single_unit * result );
	CHECK( single <= 2.0 * 16.0 * single_unit * result );
	// The same in double.
	const auto double_unit = std::ldexp(1.0, -53);
	CHECK( twice >= 2.0 * 4.0 * double_unit * result );
	CHECK( twice <= 2.0 * 16.0 * double_unit * result );
	// The rounding to half precision dominates.
	CHECK( half >= 2.0 * std::ldexp(1.0, -11) * result );
	CHECK( half <= 2.1 * std::ldexp(1.0, -11) * result );
}

TEST_CASE(
	"measure_softmax_distance should grow with the distance of the element "
	"below the largest",
	"[softmax_tolerance][cpu]"
)
{
	const auto line = make_line(2, 0.0, 1.0 + std::exp(-50.0), 0.0);
	const auto close = measure_softmax_distance(
		numerical_type::float32,
		line,
		0.0
	) / (1.0 / line.total);
	const auto far = measure_softmax_distance(
		numerical_type::float32,
		line,
		-50.0
	) / (std::exp(-50.0) / line.total);

	CHECK( far > close );
	CHECK( far >= 2.0 * 50.0 * std::ldexp(1.0, -24) );
}

TEST_CASE(
	"measure_softmax_distance should be a number for an element far below "
	"the largest",
	"[softmax_tolerance][cpu]"
)
{
	const auto largest = std::numeric_limits<float>::max();
	const auto line = make_line(2, largest, 1.0, 0.0);

	for (const auto type : {
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64
	})
	{
		const auto distance = measure_softmax_distance(type, line, -largest);
		CHECK_FALSE( std::isnan(distance) );
		CHECK( std::isfinite(distance) );
	}
}

TEST_CASE(
	"measure_softmax_distance should allow an absolute error among "
	"subnormal results",
	"[softmax_tolerance][cpu]"
)
{
	const auto line = make_line(2, 0.0, 1.0, 0.0);

	CHECK(
		measure_softmax_distance(numerical_type::float32, line, -100.0) >=
		std::ldexp(1.0, -149)
	);
}
