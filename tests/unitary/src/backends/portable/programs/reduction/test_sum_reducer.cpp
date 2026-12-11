// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;
using rexlib::test::stand_in_complex;

TEST_CASE(
	"sum_reducer should merge two accumulators into their sum",
	"[sum_reducer]"
)
{
	const sum_reducer reducer;

	CHECK( reducer.merge(2, 5) == 7 );
	CHECK( reducer.merge(1.5, 0.25) == 1.75 );
	CHECK(
		reducer.merge(
			stand_in_complex<double>(1.0, 2.0),
			stand_in_complex<double>(0.5, -3.0)
		) == stand_in_complex<double>(1.5, -1.0)
	);
}

TEST_CASE(
	"sum_reducer should wrap the sum to the type of the accumulator",
	"[sum_reducer]"
)
{
	const sum_reducer reducer;

	CHECK(
		reducer.merge(std::uint8_t(200), std::uint8_t(100))
			== std::uint8_t(44)
	);
	CHECK(
		reducer.merge(std::numeric_limits<std::int32_t>::max(), std::int32_t(1))
			== std::numeric_limits<std::int32_t>::lowest()
	);
	CHECK(
		reducer.merge(
			std::numeric_limits<std::int64_t>::lowest(),
			std::int64_t(-1)
		) == std::numeric_limits<std::int64_t>::max()
	);
}

TEST_CASE(
	"sum_reducer should merge booleans as a disjunction",
	"[sum_reducer]"
)
{
	const sum_reducer reducer;

	CHECK_FALSE( reducer.merge(false, false) );
	CHECK( reducer.merge(true, false) );
	CHECK( reducer.merge(true, true) );
}

TEST_CASE(
	"sum_reducer should have zero as its identity",
	"[sum_reducer]"
)
{
	const sum_reducer reducer;

	CHECK( reducer.identity<int>() == 0 );
	CHECK( reducer.identity<double>() == 0.0 );
	CHECK_FALSE( std::signbit(reducer.identity<double>()) );
	CHECK_FALSE( reducer.identity<bool>() );
	CHECK(
		reducer.identity<stand_in_complex<float>>()
			== stand_in_complex<float>(0.0F, 0.0F)
	);
	CHECK(
		reducer.identity<std::complex<double>>() == std::complex<double>()
	);
}

TEST_CASE(
	"sum_arithmetic should add two values, leaving any unchanged with "
	"zero",
	"[sum_reducer]"
)
{
	CHECK( sum_arithmetic::combine(2, 5) == 7 );
	CHECK( sum_arithmetic::combine(0.5, 0.25) == 0.75 );
	CHECK( sum_arithmetic::neutral() == 0 );
}
