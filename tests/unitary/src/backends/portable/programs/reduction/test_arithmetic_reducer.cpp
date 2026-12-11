// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/arithmetic_reducer.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <type_traits>

using namespace rexlib::portable;
using rexlib::test::stand_in_complex;

namespace
{

// An arithmetic that no reducer uses, so that the test sees the reducer
// take its operation and its neutral value from the policy.
struct difference_arithmetic
{
	template <typename T>
	static T combine(T x, T y) noexcept
	{
		return x - y;
	}

	static int neutral() noexcept
	{
		return 7;
	}
};

using reducer_type = arithmetic_reducer<difference_arithmetic>;

} // anonymous namespace

TEST_CASE(
	"arithmetic_reducer should accumulate in the type the output is "
	"computed in",
	"[arithmetic_reducer]"
)
{
	STATIC_REQUIRE(
		std::is_same<
			reducer_type::accumulator_type<double, float>,
			double
		>::value
	);
	STATIC_REQUIRE(
		std::is_same<
			reducer_type::accumulator_type<float, double>,
			float
		>::value
	);
}

TEST_CASE(
	"arithmetic_reducer should lift an element as it is",
	"[arithmetic_reducer]"
)
{
	const reducer_type reducer;

	CHECK( reducer.lift<int>(7) == 7 );
	CHECK( std::signbit(reducer.lift<double>(-0.0)) );
	CHECK(
		reducer.lift<stand_in_complex<float>>(
			stand_in_complex<float>(1.0F, -2.0F)
		) == stand_in_complex<float>(1.0F, -2.0F)
	);
}

TEST_CASE(
	"arithmetic_reducer should merge two accumulators with the policy's "
	"operation, in their order",
	"[arithmetic_reducer]"
)
{
	const reducer_type reducer;

	CHECK( reducer.merge(2, 5) == -3 );
	CHECK( reducer.merge(1.5, 0.25) == 1.25 );
	CHECK(
		reducer.merge(
			stand_in_complex<double>(1.0, 2.0),
			stand_in_complex<double>(0.5, -3.0)
		) == stand_in_complex<double>(0.5, 5.0)
	);
}

TEST_CASE(
	"arithmetic_reducer should finalize to the accumulator",
	"[arithmetic_reducer]"
)
{
	const reducer_type reducer;

	CHECK( reducer.finalize(12, 4) == 12 );
	CHECK( std::signbit(reducer.finalize(-0.0, 1)) );
}

TEST_CASE(
	"arithmetic_reducer should have the policy's neutral value as its "
	"identity",
	"[arithmetic_reducer]"
)
{
	const reducer_type reducer;

	CHECK( reducer.identity<int>() == 7 );
	CHECK( reducer.identity<double>() == 7.0 );
	CHECK( reducer.identity<bool>() );
	CHECK(
		reducer.identity<stand_in_complex<float>>()
			== stand_in_complex<float>(7.0F, 0.0F)
	);
	CHECK(
		reducer.identity<std::complex<double>>()
			== std::complex<double>(7.0, 0.0)
	);
}
