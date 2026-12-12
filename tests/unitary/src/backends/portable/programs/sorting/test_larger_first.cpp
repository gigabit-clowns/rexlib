// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/sorting/larger_first.hpp>

#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"larger_first should put the larger of two integers first",
	"[larger_first]"
)
{
	const larger_first order;

	CHECK( order(7, 3) );
	CHECK_FALSE( order(3, 7) );
	CHECK_FALSE( order(5, 5) );
	CHECK( order(std::uint8_t(200), std::uint8_t(100)) );
	CHECK( order(std::int8_t(127), std::int8_t(-128)) );
}

TEST_CASE(
	"larger_first should put a set boolean before a clear one",
	"[larger_first]"
)
{
	const larger_first order;

	CHECK( order(true, false) );
	CHECK_FALSE( order(false, true) );
	CHECK_FALSE( order(true, true) );
	CHECK_FALSE( order(false, false) );
}

TEST_CASE(
	"larger_first should put a NaN before every number and tie NaNs and "
	"zeros of opposite signs",
	"[larger_first]"
)
{
	const larger_first order;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( order(1.5, -2.0) );
	CHECK_FALSE( order(-2.0, 1.5) );
	CHECK( order(nan, infinity) );
	CHECK_FALSE( order(infinity, nan) );
	CHECK_FALSE( order(nan, -nan) );
	CHECK_FALSE( order(-nan, nan) );
	CHECK_FALSE( order(-0.0, 0.0) );
	CHECK_FALSE( order(0.0, -0.0) );
	CHECK( order(infinity, std::numeric_limits<double>::max()) );
}
