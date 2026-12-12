// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "vecdot_tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cmath>
#include <cstdint>
#include <limits>

using namespace rexlib;
using rexlib::cuda::make_vecdot_tolerance;
using rexlib::cuda::measure_vecdot_distance;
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

const double single_unit = std::ldexp(1.0, -24);
const double double_unit = std::ldexp(1.0, -53);

} // anonymous namespace

TEST_CASE(
	"measure_vecdot_distance should allow a rounding of each product on "
	"top of the additions",
	"[vecdot_tolerance][cpu]"
)
{
	const auto line = make_line(5, 10.0, 3.0);

	const auto single = measure_vecdot_distance(numerical_type::float32, line);
	const auto twice = measure_vecdot_distance(numerical_type::float64, line);

	CHECK( single >= twice_gamma(5, single_unit, 10.0) );
	CHECK( single <= twice_gamma(5, single_unit, 10.0) * 1.000001 );
	CHECK( twice >= twice_gamma(5, double_unit, 10.0) );
	CHECK( twice <= twice_gamma(5, double_unit, 10.0) * 1.000001 );
}

TEST_CASE(
	"measure_vecdot_distance should allow two roundings of each complex "
	"product, by its larger part",
	"[vecdot_tolerance][cpu]"
)
{
	auto line = make_line(5, 4.0, 1.0);
	line.magnitudes[1] = 10.0;
	line.sums[1] = 2.0;
	line.are_whole[1] = false;

	const auto distance =
		measure_vecdot_distance(numerical_type::complex_float32, line);

	CHECK( distance >= twice_gamma(6, single_unit, 10.0) );
	CHECK( distance <= twice_gamma(6, single_unit, 10.0) * 1.000001 );
}

TEST_CASE(
	"measure_vecdot_distance should take the products of halves as exact",
	"[vecdot_tolerance][cpu]"
)
{
	const auto line = make_line(5, 10.0, 3.0);
	const auto half_rounding = std::ldexp(3.0, -10) + std::ldexp(1.0, -24);

	const auto real = measure_vecdot_distance(numerical_type::float16, line);
	const auto complex =
		measure_vecdot_distance(numerical_type::complex_float16, line);

	CHECK( real >= twice_gamma(4, single_unit, 10.0) + half_rounding );
	CHECK(
		real <= twice_gamma(4, single_unit, 10.0) + half_rounding * 1.001
	);
	CHECK( complex >= twice_gamma(5, single_unit, 10.0) + half_rounding );
	CHECK(
		complex <= twice_gamma(5, single_unit, 10.0) + half_rounding * 1.001
	);
	// A single product of halves rounds to half precision alike.
	CHECK(
		measure_vecdot_distance(numerical_type::float16, make_line(1, 0.3, 0.3))
			== 0.0
	);
}

TEST_CASE(
	"measure_vecdot_distance should compare exactly where no step rounds",
	"[vecdot_tolerance][cpu]"
)
{
	CHECK(
		measure_vecdot_distance(numerical_type::float32, make_line(0, 0.0, 0.0))
			== 0.0
	);
	CHECK(
		measure_vecdot_distance(
			numerical_type::float32,
			make_line(1000, std::ldexp(1.0, 24), 7.0, true)
		) == 0.0
	);
	CHECK(
		measure_vecdot_distance(
			numerical_type::complex_float64,
			make_line(1000, std::ldexp(1.0, 53), 7.0, true)
		) == 0.0
	);
	CHECK(
		measure_vecdot_distance(
			numerical_type::float32,
			make_line(3, std::ldexp(1.0, 25), 7.0, true)
		) > 0.0
	);
}

TEST_CASE(
	"measure_vecdot_distance should not compare short lines exactly",
	"[vecdot_tolerance][cpu]"
)
{
	// The device may fuse the second product into the first, where the
	// CPU rounds both; and it fuses a complex product on its own.
	CHECK(
		measure_vecdot_distance(numerical_type::float32, make_line(2, 0.3, 0.1))
			> 0.0
	);
	CHECK(
		measure_vecdot_distance(
			numerical_type::complex_float64,
			make_line(1, 0.3, 0.1)
		) > 0.0
	);
}

TEST_CASE(
	"measure_vecdot_distance should allow the rounding of products into "
	"the subnormal range",
	"[vecdot_tolerance][cpu]"
)
{
	const auto smallest = static_cast<double>(
		std::numeric_limits<float>::denorm_min()
	);
	const auto line = make_line(3, smallest / 2.0, smallest / 2.0);

	CHECK(
		measure_vecdot_distance(numerical_type::float32, line)
			>= 2.0 * 3.0 * smallest
	);
	CHECK(
		measure_vecdot_distance(numerical_type::complex_float32, line)
			>= 2.0 * 9.0 * smallest
	);
}

TEST_CASE(
	"measure_vecdot_distance should allow anything where the order may "
	"overflow",
	"[vecdot_tolerance][cpu]"
)
{
	const auto largest =
		static_cast<double>(std::numeric_limits<float>::max());
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK(
		std::isinf(
			measure_vecdot_distance(
				numerical_type::float32,
				make_line(3, largest, 1.0)
			)
		)
	);
	// A pair of finite doubles whose product overflows double.
	CHECK(
		std::isinf(
			measure_vecdot_distance(
				numerical_type::float64,
				make_line(3, infinity, 1.0)
			)
		)
	);
	CHECK(
		std::isinf(
			measure_vecdot_distance(
				numerical_type::float16,
				make_line(3, 70000.0, 65519.999)
			)
		)
	);
}

TEST_CASE(
	"make_vecdot_tolerance should be exact for integers and a distance "
	"for inexact types",
	"[vecdot_tolerance][cpu]"
)
{
	CHECK( make_vecdot_tolerance(numerical_type::int32, 0).is_exact() );
	CHECK( make_vecdot_tolerance(numerical_type::uint64, 1).is_exact() );
	CHECK(
		make_vecdot_tolerance(numerical_type::float32, 0)
			.is_within_distances()
	);
	CHECK(
		make_vecdot_tolerance(numerical_type::complex_float16, 2)
			.is_within_distances()
	);
}
