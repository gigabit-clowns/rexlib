// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/extremum_reducer.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

namespace
{

using smallest_reducer = extremum_reducer<extremum::smallest>;
using largest_reducer = extremum_reducer<extremum::largest>;

template <typename T>
bool is_identical(T x, T y)
{
	return x == y && std::signbit(x) == std::signbit(y);
}

} // anonymous namespace

TEST_CASE(
	"extremum_reducer should accumulate in the type the output is computed "
	"in",
	"[extremum_reducer]"
)
{
	STATIC_REQUIRE(
		std::is_same<
			smallest_reducer::accumulator_type<double, float>,
			double
		>::value
	);
	STATIC_REQUIRE(
		std::is_same<
			largest_reducer::accumulator_type<float, double>,
			float
		>::value
	);
}

TEST_CASE(
	"extremum_reducer should lift an element as it is",
	"[extremum_reducer]"
)
{
	const smallest_reducer reducer;

	CHECK( reducer.lift<int>(-7) == -7 );
	CHECK( std::signbit(reducer.lift<double>(-0.0)) );
}

TEST_CASE(
	"extremum_reducer should merge two accumulators into the smaller of "
	"them for the smallest",
	"[extremum_reducer]"
)
{
	const smallest_reducer reducer;

	CHECK( reducer.merge(3, -5) == -5 );
	CHECK( reducer.merge(-5, 3) == -5 );
	CHECK( reducer.merge(1.5F, 0.25F) == 0.25F );
	CHECK( reducer.merge(0.25, 1.5) == 0.25 );
	CHECK( reducer.merge(true, false) == false );
}

TEST_CASE(
	"extremum_reducer should merge two accumulators into the larger of "
	"them for the largest",
	"[extremum_reducer]"
)
{
	const largest_reducer reducer;

	CHECK( reducer.merge(3, -5) == 3 );
	CHECK( reducer.merge(-5, 3) == 3 );
	CHECK( reducer.merge(1.5F, 0.25F) == 1.5F );
	CHECK( reducer.merge(0.25, 1.5) == 1.5 );
	CHECK( reducer.merge(false, true) == true );
}

TEST_CASE(
	"extremum_reducer should let a NaN win in either place",
	"[extremum_reducer]"
)
{
	const smallest_reducer smallest;
	const largest_reducer largest;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( std::isnan(smallest.merge(nan, 1.0)) );
	CHECK( std::isnan(smallest.merge(1.0, nan)) );
	CHECK( std::isnan(smallest.merge(-HUGE_VAL, nan)) );
	CHECK( std::isnan(largest.merge(nan, 1.0)) );
	CHECK( std::isnan(largest.merge(1.0, nan)) );
	CHECK( std::isnan(largest.merge(HUGE_VAL, nan)) );
}

TEST_CASE(
	"extremum_reducer should keep the first of two NaNs",
	"[extremum_reducer]"
)
{
	const smallest_reducer reducer;
	const auto first = std::nan("1");
	const auto second = -std::nan("2");

	CHECK_FALSE( std::signbit(reducer.merge(first, second)) );
	CHECK( std::signbit(reducer.merge(second, first)) );
}

TEST_CASE(
	"extremum_reducer should take -0 of two zeros of opposite signs for the "
	"smallest, in either order",
	"[extremum_reducer]"
)
{
	const smallest_reducer reducer;

	CHECK( is_identical(reducer.merge(-0.0, 0.0), -0.0) );
	CHECK( is_identical(reducer.merge(0.0, -0.0), -0.0) );
	CHECK( is_identical(reducer.merge(-0.0F, -0.0F), -0.0F) );
	CHECK( is_identical(reducer.merge(0.0F, 0.0F), 0.0F) );
}

TEST_CASE(
	"extremum_reducer should take +0 of two zeros of opposite signs for the "
	"largest, in either order",
	"[extremum_reducer]"
)
{
	const largest_reducer reducer;

	CHECK( is_identical(reducer.merge(-0.0, 0.0), 0.0) );
	CHECK( is_identical(reducer.merge(0.0, -0.0), 0.0) );
	CHECK( is_identical(reducer.merge(-0.0F, -0.0F), -0.0F) );
	CHECK( is_identical(reducer.merge(0.0F, 0.0F), 0.0F) );
}

TEST_CASE(
	"extremum_reducer should finalize to the accumulator",
	"[extremum_reducer]"
)
{
	const largest_reducer reducer;

	CHECK( reducer.finalize(12, 4) == 12 );
	CHECK( std::signbit(reducer.finalize(-0.0, 1)) );
}
