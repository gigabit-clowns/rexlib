// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/product_reducer.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;
using rexlib::test::stand_in_complex;

TEST_CASE(
	"product_reducer should merge two accumulators into their product",
	"[product_reducer]"
)
{
	const product_reducer reducer;

	CHECK( reducer.merge(3, -5) == -15 );
	CHECK( reducer.merge(1.5, 0.25) == 0.375 );
	CHECK(
		reducer.merge(
			std::complex<double>(1.0, 2.0),
			std::complex<double>(3.0, -1.0)
		) == std::complex<double>(5.0, 5.0)
	);
	CHECK( reducer.merge(true, false) == false );
	CHECK( reducer.merge(true, true) == true );
}

TEST_CASE(
	"product_reducer should wrap the product to the type of the accumulator",
	"[product_reducer]"
)
{
	const product_reducer reducer;

	CHECK(
		reducer.merge(std::uint8_t(16), std::uint8_t(17)) == std::uint8_t(16)
	);
	CHECK(
		reducer.merge(std::numeric_limits<std::int32_t>::max(), std::int32_t(2))
			== std::int32_t(-2)
	);
}

TEST_CASE(
	"product_reducer should have one as its identity",
	"[product_reducer]"
)
{
	const product_reducer reducer;

	CHECK( reducer.identity<int>() == 1 );
	CHECK( reducer.identity<double>() == 1.0 );
	CHECK( reducer.identity<bool>() );
	CHECK(
		reducer.identity<stand_in_complex<float>>()
			== stand_in_complex<float>(1.0F, 0.0F)
	);
}

TEST_CASE(
	"product_arithmetic should multiply two values, leaving any unchanged with "
	"one",
	"[product_reducer]"
)
{
	CHECK( product_arithmetic::combine(3, -5) == -15 );
	CHECK( product_arithmetic::combine(0.5, 0.25) == 0.125 );
	CHECK( product_arithmetic::neutral() == 1 );
}
