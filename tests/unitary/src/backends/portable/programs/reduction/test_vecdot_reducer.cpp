// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>
#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;
using rexlib::test::stand_in_complex;

TEST_CASE(
	"vecdot_reducer should lift a pair of elements into their product",
	"[vecdot_reducer]"
)
{
	const vecdot_reducer reducer;

	CHECK( reducer.lift<int>(3, -4) == -12 );
	CHECK( reducer.lift<double>(1.5, 0.25) == 0.375 );
	CHECK( reducer.lift<std::int64_t>(3, 5) == std::int64_t(15) );
}

TEST_CASE(
	"vecdot_reducer should conjugate the first element of a complex pair",
	"[vecdot_reducer]"
)
{
	const vecdot_reducer reducer;
	using complex_type = stand_in_complex<double>;

	// (1 - 2i)(3 + 4i) = 11 - 2i.
	CHECK(
		reducer.lift<complex_type>(complex_type(1.0, 2.0), complex_type(3.0, 4.0))
			== complex_type(11.0, -2.0)
	);
	// A value with itself gives its squared magnitude.
	CHECK(
		reducer.lift<complex_type>(complex_type(3.0, 4.0), complex_type(3.0, 4.0))
			== complex_type(25.0, 0.0)
	);
}

TEST_CASE(
	"vecdot_reducer should wrap products and sums to the accumulator type",
	"[vecdot_reducer]"
)
{
	const vecdot_reducer reducer;
	constexpr auto largest = std::numeric_limits<std::int32_t>::max();
	constexpr auto lowest = std::numeric_limits<std::int32_t>::lowest();

	CHECK( reducer.lift<std::int32_t>(largest, std::int32_t(2)) == -2 );
	CHECK(
		reducer.lift<std::uint16_t>(std::uint16_t(65535), std::uint16_t(65535))
			== std::uint16_t(1)
	);
	CHECK(
		accumulate(reducer, largest, std::int32_t(1), std::int32_t(1))
			== lowest
	);
}

TEST_CASE(
	"vecdot_reducer should add as sum_reducer does",
	"[vecdot_reducer]"
)
{
	const vecdot_reducer reducer;

	CHECK( reducer.merge(2, 5) == 7 );
	CHECK( reducer.finalize(1.5, 4) == 1.5 );
	CHECK( reducer.identity<double>() == 0.0 );
	CHECK_FALSE( std::signbit(reducer.identity<double>()) );
	CHECK(
		reducer.identity<stand_in_complex<float>>()
			== stand_in_complex<float>(0.0F, 0.0F)
	);
}
