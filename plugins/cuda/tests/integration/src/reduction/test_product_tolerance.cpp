// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "product_tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstdint>
#include <limits>

using namespace rexlib;
using rexlib::cuda::measure_product_distance;
using rexlib::cuda::product_line;

namespace
{

/// A line of nonzero, finite factors.
product_line make_line(
	std::uint64_t count,
	double log2_smallest,
	double log2_largest
)
{
	product_line line;
	line.count = count;
	line.log2_smallest = log2_smallest;
	line.log2_largest = log2_largest;
	line.log2_modulus = log2_smallest + log2_largest;
	return line;
}

/// Twice γ(k) of a unit roundoff times a modulus.
double twice_gamma(double k, double unit, double modulus)
{
	const auto rounding = k * unit;
	return 2.0 * rounding / (1.0 - rounding) * modulus;
}

} // anonymous namespace

TEST_CASE(
	"measure_product_distance should allow twice the relative error of a "
	"product in any order",
	"[product_tolerance][cpu]"
)
{
	const auto line = make_line(5, -3.0, 5.0);

	const auto single =
		measure_product_distance(numerical_type::float32, line);
	const auto twice = measure_product_distance(numerical_type::float64, line);

	CHECK( single == twice_gamma(4.0, std::ldexp(1.0, -24), 4.0) );
	CHECK( twice == twice_gamma(4.0, std::ldexp(1.0, -53), 4.0) );
}

TEST_CASE(
	"measure_product_distance should bound a complex product in modulus, "
	"with the underflow of a part",
	"[product_tolerance][cpu]"
)
{
	const auto line = make_line(5, -3.0, 5.0);
	const auto unit = std::ldexp(1.0, -24);

	const auto distance =
		measure_product_distance(numerical_type::complex_float32, line);

	CHECK( distance >= twice_gamma(4.0 * std::sqrt(5.0), unit, 4.0) );
	CHECK(
		distance <= twice_gamma(4.0 * std::sqrt(5.0), unit, 4.0) +
			16.0 * 32.0 * std::ldexp(1.0, -149)
	);
}

TEST_CASE(
	"measure_product_distance should add the rounding to half precision of "
	"each side",
	"[product_tolerance][cpu]"
)
{
	const auto line = make_line(5, -3.0, 5.0);

	const auto distance =
		measure_product_distance(numerical_type::float16, line);

	CHECK(
		distance >
		twice_gamma(4.0, std::ldexp(1.0, -24), 4.0) + std::ldexp(4.0, -10)
	);
}

TEST_CASE(
	"measure_product_distance should compare exactly where both sides "
	"compute the same",
	"[product_tolerance][cpu]"
)
{
	// At most one multiplication of real factors.
	CHECK(
		measure_product_distance(
			numerical_type::float32,
			make_line(2, -200.0, 200.0)
		) == 0.0
	);
	CHECK(
		measure_product_distance(
			numerical_type::complex_float32,
			make_line(1, 0.0, 3.0)
		) == 0.0
	);
	CHECK(
		measure_product_distance(
			numerical_type::complex_float32,
			make_line(2, 0.0, 3.0)
		) > 0.0
	);

	// A zero or a NaN decides a real product in any order.
	auto zero = make_line(4, -3.0, 5.0);
	zero.has_zero = true;
	auto nan = make_line(4, -3.0, 5.0);
	nan.has_non_finite = true;
	CHECK( measure_product_distance(numerical_type::float32, zero) == 0.0 );
	CHECK( measure_product_distance(numerical_type::float32, nan) == 0.0 );
	CHECK(
		measure_product_distance(numerical_type::complex_float32, zero) > 0.0
	);
}

TEST_CASE(
	"measure_product_distance should let anything agree where a partial "
	"product may leave the normal range",
	"[product_tolerance][cpu]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK(
		measure_product_distance(
			numerical_type::float32,
			make_line(3, -10.0, 128.0)
		) == infinity
	);
	CHECK(
		measure_product_distance(
			numerical_type::float32,
			make_line(3, -127.0, 10.0)
		) == infinity
	);
	CHECK(
		measure_product_distance(
			numerical_type::float64,
			make_line(3, -127.0, 128.0)
		) < infinity
	);

	// A real half product beyond its range is an infinity on both sides.
	CHECK(
		measure_product_distance(
			numerical_type::float16,
			make_line(3, 0.0, 17.0)
		) == 0.0
	);
	CHECK(
		measure_product_distance(
			numerical_type::float16,
			make_line(3, 0.0, std::log2(65520.0))
		) == infinity
	);
}

TEST_CASE(
	"make_product_tolerance should be exact on types whose products wrap",
	"[product_tolerance][cpu]"
)
{
	CHECK(
		cuda::make_product_tolerance(numerical_type::uint16, { 0 }).is_exact()
	);
	CHECK(
		cuda::make_product_tolerance(numerical_type::float64, { 0 })
			.is_within_distances()
	);
}
