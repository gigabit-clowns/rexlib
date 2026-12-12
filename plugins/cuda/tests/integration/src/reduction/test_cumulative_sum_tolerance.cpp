// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "cumulative_sum_tolerance.hpp"
#include "sum_tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

using namespace rexlib;
using rexlib::cuda::add_in_half;
using rexlib::cuda::measure_cumulative_sum_distance;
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

constexpr std::array<double, 2> unused = { 0.0, 0.0 };

} // anonymous namespace

TEST_CASE(
	"measure_cumulative_sum_distance should bound a prefix as a sum of its "
	"terms",
	"[cumulative_sum_tolerance][cpu]"
)
{
	const auto line = make_line(5, 10.0, 3.0);

	for (
		const auto type :
		{ numerical_type::float32, numerical_type::float64,
			numerical_type::complex_float32 }
	)
	{
		CHECK(
			measure_cumulative_sum_distance(type, line, unused) ==
			measure_sum_distance(type, line)
		);
	}
}

TEST_CASE(
	"measure_cumulative_sum_distance should be exact on two terms and on "
	"whole numbers held exactly",
	"[cumulative_sum_tolerance][cpu]"
)
{
	const std::array<double, 2> sequential = { 0.5, 0.0 };

	CHECK(
		measure_cumulative_sum_distance(
			numerical_type::float32,
			make_line(2, 1.0e30, 1.0),
			unused
		) == 0.0
	);
	CHECK(
		measure_cumulative_sum_distance(
			numerical_type::float16,
			make_line(2, 60000.0, 0.5),
			sequential
		) == 0.0
	);
	CHECK(
		measure_cumulative_sum_distance(
			numerical_type::float16,
			make_line(1000, 2048.0, 10.0, true),
			sequential
		) == 0.0
	);
	CHECK(
		measure_cumulative_sum_distance(
			numerical_type::float16,
			make_line(1000, 4096.0, 10.0, true),
			{ 10.0, 0.0 }
		) > 0.0
	);
}

TEST_CASE(
	"measure_cumulative_sum_distance should add the CPU's measured "
	"distance to the device's bound on float16",
	"[cumulative_sum_tolerance][cpu]"
)
{
	const auto line = make_line(5000, 50.0, 5.0);
	const auto exact = measure_cumulative_sum_distance(
		numerical_type::float16,
		line,
		{ 5.0, 0.0 }
	);
	const auto off = measure_cumulative_sum_distance(
		numerical_type::float16,
		line,
		{ 5.25, 0.0 }
	);

	CHECK( std::isfinite(exact) );
	CHECK( exact > 0.0 );
	CHECK( exact < 0.05 );
	CHECK( std::abs(off - exact - 0.25) < 1.0e-9 );
}

TEST_CASE(
	"measure_cumulative_sum_distance should be infinite where the order "
	"decides an overflow",
	"[cumulative_sum_tolerance][cpu]"
)
{
	constexpr auto infinity = std::numeric_limits<double>::infinity();

	CHECK(
		std::isinf(
			measure_cumulative_sum_distance(
				numerical_type::float16,
				make_line(10, 100.0, 1.5),
				{ infinity, 0.0 }
			)
		)
	);
	CHECK(
		std::isinf(
			measure_cumulative_sum_distance(
				numerical_type::float16,
				make_line(10, 70000.0, 65519.99),
				{ 65504.0, 0.0 }
			)
		)
	);
	CHECK(
		std::isinf(
			measure_cumulative_sum_distance(
				numerical_type::float32,
				make_line(
					10,
					std::numeric_limits<float>::max(),
					1.0
				),
				unused
			)
		)
	);
}

TEST_CASE(
	"add_in_half should add in single precision and round to half "
	"precision",
	"[cumulative_sum_tolerance][cpu]"
)
{
	CHECK( add_in_half(0.0, 0.5) == 0.5 );
	CHECK( add_in_half(2048.0, 1.0) == 2048.0 );
	CHECK( add_in_half(2048.0, 3.0) == 2052.0 );
	CHECK( std::isinf(add_in_half(65504.0, 16.0)) );
}

TEST_CASE(
	"make_cumulative_sum_tolerance should be exact on types whose sums wrap "
	"and take one axis",
	"[cumulative_sum_tolerance][cpu]"
)
{
	CHECK(
		cuda::make_cumulative_sum_tolerance(numerical_type::int32, { 0 })
			.is_exact()
	);
	CHECK(
		cuda::make_cumulative_sum_tolerance(numerical_type::float16, { 1 })
			.is_within_distances()
	);
	CHECK_THROWS_AS(
		cuda::make_cumulative_sum_tolerance(numerical_type::float32, { 0, 1 }),
		std::invalid_argument
	);
}
