// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "logsumexp_tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstdint>
#include <limits>

using namespace rexlib;
using rexlib::cuda::logsumexp_line;
using rexlib::cuda::measure_logsumexp_distance;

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

} // anonymous namespace

TEST_CASE(
	"measure_logsumexp_distance should be exact where no element is "
	"exponentiated",
	"[logsumexp_tolerance][cpu]"
)
{
	auto one = make_line(1, 3.0, 1.0, 0.0);
	auto beside_lowest = make_line(4, 3.0, 1.0, 0.0);
	beside_lowest.finite_count = 1;
	logsumexp_line lowest;
	lowest.count = 2;
	auto not_a_number = make_line(3, 3.0, 2.0, 1.0);
	not_a_number.has_nan = true;
	auto highest = make_line(3, 3.0, 2.0, 1.0);
	highest.has_positive_infinity = true;
	const logsumexp_line empty;

	for (const auto type : {
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64
	})
	{
		CHECK( measure_logsumexp_distance(type, one) == 0.0 );
		CHECK( measure_logsumexp_distance(type, beside_lowest) == 0.0 );
		CHECK( measure_logsumexp_distance(type, lowest) == 0.0 );
		CHECK( measure_logsumexp_distance(type, not_a_number) == 0.0 );
		CHECK( measure_logsumexp_distance(type, highest) == 0.0 );
		CHECK( measure_logsumexp_distance(type, empty) == 0.0 );
	}
}

TEST_CASE(
	"measure_logsumexp_distance should allow the rounding of the result and "
	"the error of the exponentials",
	"[logsumexp_tolerance][cpu]"
)
{
	// Three elements, 3, 2 and 1.
	const auto total = 1.0 + std::exp(-1.0) + std::exp(-2.0);
	const auto spread = std::exp(-1.0) + 2.0 * std::exp(-2.0);
	const auto line = make_line(3, 3.0, total, spread);
	const auto result = 3.0 + std::log(total);

	const auto single =
		measure_logsumexp_distance(numerical_type::float32, line);
	const auto twice =
		measure_logsumexp_distance(numerical_type::float64, line);
	const auto half =
		measure_logsumexp_distance(numerical_type::float16, line);

	// Each side's rounding to float, and the exponentials in float.
	const auto single_unit = std::ldexp(1.0, -24);
	CHECK( single >= 2.0 * single_unit * result + 8.0 * single_unit );
	CHECK( single <= 2.0 * single_unit * result + 16.0 * single_unit );
	// No rounding but the double's, of the exponentials and the sums.
	CHECK( twice > 0.0 );
	CHECK( twice <= 32.0 * std::ldexp(1.0, -53) * result );
	// The rounding to half precision dominates.
	CHECK( half >= 2.0 * std::ldexp(1.0, -11) * result );
	CHECK( half <= 2.1 * std::ldexp(1.0, -11) * result + 1e-5 );
}

TEST_CASE(
	"measure_logsumexp_distance should grow with the spread of the elements "
	"below the largest",
	"[logsumexp_tolerance][cpu]"
)
{
	const auto close = make_line(2, 0.0, 1.5, 0.5);
	const auto far = make_line(2, 0.0, 1.5, 50.0);

	CHECK(
		measure_logsumexp_distance(numerical_type::float32, far) >
		measure_logsumexp_distance(numerical_type::float32, close)
	);
}

TEST_CASE(
	"measure_logsumexp_distance should leave a result unbounded where it "
	"may overflow on one side only, and exact where on both",
	"[logsumexp_tolerance][cpu]"
)
{
	// 65504 + 16 is 65520, where half precision overflows.
	const auto edge = make_line(2, 65504.0, std::exp(16.0), 0.0);
	// 65504 + log(1e12) is beyond any rounding.
	const auto beyond = make_line(2, 65504.0, 1e12, 0.0);
	const auto inside = make_line(2, 60000.0, 2.0, 0.0);

	CHECK(
		measure_logsumexp_distance(numerical_type::float16, edge) ==
		std::numeric_limits<double>::infinity()
	);
	CHECK( measure_logsumexp_distance(numerical_type::float16, beyond) == 0.0 );
	CHECK(
		std::isfinite(
			measure_logsumexp_distance(numerical_type::float16, inside)
		)
	);
}

TEST_CASE(
	"measure_logsumexp_distance should allow an absolute error where the "
	"largest element and the logarithm cancel",
	"[logsumexp_tolerance][cpu]"
)
{
	// -log(2) and itself: the result is 0, but each side rounds the sum
	// and its log1p in float, which moves it by a rounding of log(2).
	const auto lowered = -std::log(2.0);
	const auto line = make_line(2, lowered, 2.0, 0.0);
	const auto unit = std::ldexp(1.0, -24);

	const auto distance =
		measure_logsumexp_distance(numerical_type::float32, line);

	CHECK( distance >= 2.0 * unit * (1.0 + std::log(2.0)) );
	CHECK( distance <= 20.0 * unit );
}
