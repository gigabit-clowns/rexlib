// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/amin_reducer.hpp>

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
	"amin_reducer should lift an element as it is",
	"[amin_reducer]"
)
{
	const amin_reducer reducer;

	CHECK( reducer.lift<int>(-7) == -7 );
	CHECK( std::signbit(reducer.lift<double>(-0.0)) );
}

TEST_CASE(
	"amin_reducer should merge two accumulators into the smaller of them",
	"[amin_reducer]"
)
{
	const amin_reducer reducer;

	CHECK( reducer.merge(3, -5) == -5 );
	CHECK( reducer.merge(-5, 3) == -5 );
	CHECK( reducer.merge(1.5F, 0.25F) == 0.25F );
	CHECK( reducer.merge(true, false) == false );
}

TEST_CASE(
	"amin_reducer should let a NaN win in either place",
	"[amin_reducer]"
)
{
	const amin_reducer reducer;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( std::isnan(reducer.merge(nan, 1.0)) );
	CHECK( std::isnan(reducer.merge(1.0, nan)) );
	CHECK( std::isnan(reducer.merge(-HUGE_VAL, nan)) );
}

TEST_CASE(
	"amin_reducer should take -0 of two zeros of opposite signs, in "
	"either order",
	"[amin_reducer]"
)
{
	const amin_reducer reducer;

	CHECK( is_identical(reducer.merge(-0.0, 0.0), -0.0) );
	CHECK( is_identical(reducer.merge(0.0, -0.0), -0.0) );
	CHECK( is_identical(reducer.merge(-0.0F, -0.0F), -0.0F) );
	CHECK( is_identical(reducer.merge(0.0F, 0.0F), 0.0F) );
}

TEST_CASE(
	"amin_reducer should finalize to the accumulator",
	"[amin_reducer]"
)
{
	const amin_reducer reducer;

	CHECK( reducer.finalize(12, 4) == 12 );
	CHECK( std::signbit(reducer.finalize(-0.0, 1)) );
}
