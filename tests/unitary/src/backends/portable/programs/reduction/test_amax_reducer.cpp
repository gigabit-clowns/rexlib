// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/amax_reducer.hpp>

#include <cmath>
#include <limits>

using namespace rexlib::portable;

namespace
{

template <typename T>
bool is_identical(T x, T y)
{
	return x == y && std::signbit(x) == std::signbit(y);
}

} // anonymous namespace

TEST_CASE(
	"amax_reducer should lift an element as it is",
	"[amax_reducer]"
)
{
	const amax_reducer reducer;

	CHECK( reducer.lift<int>(-7) == -7 );
	CHECK( std::signbit(reducer.lift<double>(-0.0)) );
}

TEST_CASE(
	"amax_reducer should merge two accumulators into the larger of them",
	"[amax_reducer]"
)
{
	const amax_reducer reducer;

	CHECK( reducer.merge(3, -5) == 3 );
	CHECK( reducer.merge(-5, 3) == 3 );
	CHECK( reducer.merge(1.5F, 0.25F) == 1.5F );
	CHECK( reducer.merge(true, false) == true );
}

TEST_CASE(
	"amax_reducer should let a NaN win in either place",
	"[amax_reducer]"
)
{
	const amax_reducer reducer;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( std::isnan(reducer.merge(nan, 1.0)) );
	CHECK( std::isnan(reducer.merge(1.0, nan)) );
	CHECK( std::isnan(reducer.merge(HUGE_VAL, nan)) );
}

TEST_CASE(
	"amax_reducer should take +0 of two zeros of opposite signs, in "
	"either order",
	"[amax_reducer]"
)
{
	const amax_reducer reducer;

	CHECK( is_identical(reducer.merge(-0.0, 0.0), 0.0) );
	CHECK( is_identical(reducer.merge(0.0, -0.0), 0.0) );
	CHECK( is_identical(reducer.merge(-0.0F, -0.0F), -0.0F) );
	CHECK( is_identical(reducer.merge(0.0F, 0.0F), 0.0F) );
}

TEST_CASE(
	"amax_reducer should finalize to the accumulator",
	"[amax_reducer]"
)
{
	const amax_reducer reducer;

	CHECK( reducer.finalize(12, 4) == 12 );
	CHECK( std::signbit(reducer.finalize(-0.0, 1)) );
}
