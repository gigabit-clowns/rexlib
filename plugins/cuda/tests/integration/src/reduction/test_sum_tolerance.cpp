// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "sum_tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstdint>
#include <limits>

using namespace rexlib;
using rexlib::cuda::measure_mean_distance;
using rexlib::cuda::measure_sum_distance;
using rexlib::cuda::reduction_line;

namespace
{

reduction_line make_line(
	std::uint64_t count,
	double magnitude,
	double sum,
	bool is_whole = false
)
{
	reduction_line line;
	line.count = count;
	line.magnitudes = { magnitude, 0.0 };
	line.sums = { sum, 0.0 };
	line.are_whole = { is_whole, true };
	return line;
}

/// Twice γ(k) of a unit roundoff times a magnitude.
double twice_gamma(std::uint64_t k, double unit, double magnitude)
{
	const auto rounding = static_cast<double>(k) * unit;
	return 2.0 * rounding / (1.0 - rounding) * magnitude;
}

} // anonymous namespace

TEST_CASE(
	"measure_sum_distance should allow twice the error of a fold in any "
	"order",
	"[sum_tolerance][cpu]"
)
{
	const auto line = make_line(5, 10.0, 3.0);

	const auto single = measure_sum_distance(numerical_type::float32, line);
	const auto twice = measure_sum_distance(numerical_type::float64, line);

	CHECK( single >= twice_gamma(4, std::ldexp(1.0, -24), 10.0) );
	CHECK( single <= twice_gamma(4, std::ldexp(1.0, -24), 10.0) * 1.000001 );
	CHECK( twice >= twice_gamma(4, std::ldexp(1.0, -53), 10.0) );
	CHECK( twice <= twice_gamma(4, std::ldexp(1.0, -53), 10.0) * 1.000001 );
}

TEST_CASE(
	"measure_sum_distance should add the rounding to half precision of "
	"each side",
	"[sum_tolerance][cpu]"
)
{
	const auto line = make_line(5, 10.0, 3.0);

	const auto distance = measure_sum_distance(numerical_type::float16, line);
	const auto fold = twice_gamma(4, std::ldexp(1.0, -24), 10.0);

	CHECK( distance >= fold + std::ldexp(3.0, -10) + std::ldexp(1.0, -24) );
	CHECK( distance <= fold + std::ldexp(3.0, -10) * 1.001 + 1e-6 );
}

TEST_CASE(
	"measure_sum_distance should compare exactly where no fold rounds",
	"[sum_tolerance][cpu]"
)
{
	CHECK(
		measure_sum_distance(
			numerical_type::float32,
			make_line(1, 0.1, 0.1)
		) == 0.0
	);
	// One addition, correctly rounded on both sides, even to an overflow.
	CHECK(
		measure_sum_distance(
			numerical_type::complex_float64,
			make_line(2, 0.3, 0.1)
		) == 0.0
	);
	CHECK(
		measure_sum_distance(
			numerical_type::float16,
			make_line(2, 131008.0, 131008.0)
		) == 0.0
	);
	CHECK(
		measure_sum_distance(
			numerical_type::float16,
			make_line(1U << 20, std::ldexp(1.0, 24), 7.0, true)
		) == 0.0
	);
	CHECK(
		measure_sum_distance(
			numerical_type::float32,
			make_line(3, std::ldexp(1.0, 25), 7.0, true)
		) > 0.0
	);
	CHECK(
		measure_sum_distance(
			numerical_type::float64,
			make_line(3, std::ldexp(1.0, 25), 7.0, true)
		) == 0.0
	);
}

TEST_CASE(
	"measure_sum_distance should let anything agree where the order "
	"decides an overflow",
	"[sum_tolerance][cpu]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();
	const auto largest_float =
		static_cast<double>(std::numeric_limits<float>::max());

	CHECK(
		measure_sum_distance(
			numerical_type::float32,
			make_line(3, largest_float, 0.0)
		) == infinity
	);
	CHECK(
		measure_sum_distance(
			numerical_type::float16,
			make_line(3, 65530.0, 65519.999)
		) == infinity
	);
	// Above the largest half on every side, the sum is an infinity on both.
	CHECK(
		measure_sum_distance(
			numerical_type::float16,
			make_line(3, 80000.0, 80000.0)
		) == 0.0
	);
	CHECK(
		measure_sum_distance(
			numerical_type::float32,
			make_line(1U << 25, 1.0, 1.0)
		) == infinity
	);
}

TEST_CASE(
	"measure_sum_distance should take the larger distance of the parts of a "
	"complex line",
	"[sum_tolerance][cpu]"
)
{
	auto line = make_line(5, 10.0, 3.0);
	line.magnitudes[1] = 20.0;
	line.are_whole[1] = false;

	CHECK(
		measure_sum_distance(numerical_type::complex_float32, line) ==
		measure_sum_distance(numerical_type::float32, make_line(5, 20.0, 0.0))
	);
}

TEST_CASE(
	"make_sum_tolerance should be exact on types whose sums wrap",
	"[sum_tolerance][cpu]"
)
{
	CHECK( cuda::make_sum_tolerance(numerical_type::int32, { 0 }).is_exact() );
	CHECK(
		cuda::make_sum_tolerance(numerical_type::boolean, { 0 }).is_exact()
	);
	CHECK(
		cuda::make_sum_tolerance(numerical_type::float32, { 0 })
			.is_within_distances()
	);
	CHECK(
		cuda::make_sum_tolerance(numerical_type::complex_float16, { 0 })
			.is_within_distances()
	);
}

TEST_CASE(
	"measure_mean_distance should allow the error of a sum divided by the "
	"count and the rounding of each quotient",
	"[sum_tolerance][cpu]"
)
{
	const auto line = make_line(5, 10.0, 3.0);
	const auto unit = std::ldexp(1.0, -24);
	const auto fold = twice_gamma(4, unit, 10.0) / 2.0;
	const auto expected = 2.0 * (fold / 5.0 + unit * (3.0 + fold) / 5.0);

	const auto distance = measure_mean_distance(numerical_type::float32, line);

	CHECK( distance >= expected );
	CHECK( distance <= expected * 1.000001 );
	CHECK(
		measure_mean_distance(numerical_type::float16, line) >
		distance + std::ldexp(0.6, -10)
	);
}

TEST_CASE(
	"measure_mean_distance should average integers in double",
	"[sum_tolerance][cpu]"
)
{
	// Exact while the sum of whole numbers stays within 2^53.
	CHECK(
		measure_mean_distance(
			numerical_type::int64,
			make_line(5, std::ldexp(1.0, 40), 7.0, true)
		) == 0.0
	);
	const auto beyond = measure_mean_distance(
		numerical_type::int64,
		make_line(5, std::ldexp(1.0, 60), 7.0, true)
	);
	CHECK( beyond > 0.0 );
	CHECK( beyond < std::ldexp(1.0, 60) * std::ldexp(1.0, -48) );
}

TEST_CASE(
	"measure_mean_distance should compare exactly where both sides compute "
	"the same",
	"[sum_tolerance][cpu]"
)
{
	CHECK(
		measure_mean_distance(numerical_type::float32, make_line(0, 0.0, 0.0))
			== 0.0
	);
	CHECK(
		measure_mean_distance(
			numerical_type::complex_float32,
			make_line(2, 0.3, 0.1)
		) == 0.0
	);
	CHECK(
		measure_mean_distance(
			numerical_type::float32,
			make_line(9, 100.0, 7.0, true)
		) == 0.0
	);
}

TEST_CASE(
	"make_mean_tolerance should give a distance per element on every type",
	"[sum_tolerance][cpu]"
)
{
	CHECK(
		cuda::make_mean_tolerance(numerical_type::int32, { 0 })
			.is_within_distances()
	);
	CHECK(
		cuda::make_mean_tolerance(numerical_type::float16, { 0 })
			.is_within_distances()
	);
}
