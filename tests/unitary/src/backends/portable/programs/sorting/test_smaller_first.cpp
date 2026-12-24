// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/sorting/smaller_first.hpp>

#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"smaller_first should put the smaller of two integers first",
	"[smaller_first]"
)
{
	const smaller_first order;

	CHECK( order(3, 7) );
	CHECK_FALSE( order(7, 3) );
	CHECK_FALSE( order(5, 5) );
	CHECK( order(std::uint8_t(100), std::uint8_t(200)) );
	CHECK( order(std::int8_t(-128), std::int8_t(127)) );
}

TEST_CASE(
	"smaller_first should put a clear boolean before a set one",
	"[smaller_first]"
)
{
	const smaller_first order;

	CHECK( order(false, true) );
	CHECK_FALSE( order(true, false) );
	CHECK_FALSE( order(true, true) );
	CHECK_FALSE( order(false, false) );
}

TEST_CASE(
	"smaller_first should put a NaN after every number and tie NaNs and "
	"zeros of opposite signs",
	"[smaller_first]"
)
{
	const smaller_first order;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( order(-2.0, 1.5) );
	CHECK_FALSE( order(1.5, -2.0) );
	CHECK( order(infinity, nan) );
	CHECK( order(-infinity, nan) );
	CHECK_FALSE( order(nan, infinity) );
	CHECK_FALSE( order(nan, -infinity) );
	CHECK_FALSE( order(nan, -nan) );
	CHECK_FALSE( order(-nan, nan) );
	CHECK_FALSE( order(-0.0, 0.0) );
	CHECK_FALSE( order(0.0, -0.0) );
	CHECK( order(-infinity, std::numeric_limits<double>::lowest()) );
}
