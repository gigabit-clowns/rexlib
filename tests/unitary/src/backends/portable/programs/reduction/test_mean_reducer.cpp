// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/mean_reducer.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>

using namespace rexlib::portable;
using rexlib::test::stand_in_complex;

TEST_CASE(
	"mean_reducer should lift an element into the accumulator's type",
	"[mean_reducer]"
)
{
	const mean_reducer reducer;

	CHECK( reducer.lift<double>(std::int32_t(-7)) == -7.0 );
	CHECK( std::signbit(reducer.lift<float>(-0.0F)) );
}

TEST_CASE(
	"mean_reducer should merge two accumulators into their sum",
	"[mean_reducer]"
)
{
	const mean_reducer reducer;

	CHECK( reducer.merge(1.5, 0.25) == 1.75 );
	CHECK( reducer.identity<double>() == 0.0 );
	CHECK(
		reducer.identity<stand_in_complex<float>>()
			== stand_in_complex<float>(0.0F, 0.0F)
	);
}

TEST_CASE(
	"mean_reducer should finalize to the sum divided by the count",
	"[mean_reducer]"
)
{
	const mean_reducer reducer;

	CHECK( reducer.finalize(7.0, 2) == 3.5 );
	CHECK( std::signbit(reducer.finalize(-0.0, 1)) );
	CHECK( std::isnan(reducer.finalize(0.0, 0)) );
}

TEST_CASE(
	"mean_reducer should divide each part of a complex sum by the count",
	"[mean_reducer]"
)
{
	const mean_reducer reducer;

	CHECK(
		reducer.finalize(std::complex<double>(3.0, -1.0), 4)
			== std::complex<double>(0.75, -0.25)
	);
	CHECK(
		reducer.finalize(stand_in_complex<float>(1.0F, 3.0F), 2)
			== stand_in_complex<float>(0.5F, 1.5F)
	);

	// Each part divided on its own: a zero part keeps its sign.
	const auto average = reducer.finalize(std::complex<double>(2.0, -0.0), 2);
	CHECK( std::signbit(average.imag()) );
}
