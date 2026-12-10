// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/selection/minimum_functor.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"minimum_functor should take the smaller of two integers",
	"[minimum_functor]"
)
{
	const minimum_functor minimum;

	CHECK( minimum(3, 7) == 3 );
	CHECK( minimum(7, 3) == 3 );
	CHECK( minimum(std::int8_t(-128), std::int8_t(127)) == -128 );
	CHECK( minimum(std::uint8_t(200), std::uint8_t(100)) == 100 );
	CHECK(
		minimum(std::uint64_t(0), std::numeric_limits<std::uint64_t>::max()) ==
		0U
	);
	CHECK(
		std::is_same<
			decltype(minimum(std::int8_t(1), std::int8_t(2))),
			std::int8_t
		>::value
	);
}

TEST_CASE(
	"minimum_functor should take the conjunction of two booleans",
	"[minimum_functor]"
)
{
	const minimum_functor minimum;

	CHECK( minimum(true, true) );
	CHECK_FALSE( minimum(true, false) );
	CHECK_FALSE( minimum(false, true) );
	CHECK_FALSE( minimum(false, false) );
}

TEST_CASE(
	"minimum_functor should take the smaller of two floating point elements",
	"[minimum_functor]"
)
{
	const minimum_functor minimum;
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( minimum(1.5, -2.0) == -2.0 );
	CHECK( minimum(-2.0F, 1.5F) == -2.0F );
	CHECK( minimum(infinity, 1.0) == 1.0 );
	CHECK( minimum(-infinity, 1.0) == -infinity );
	CHECK( std::is_same<decltype(minimum(1.0F, 2.0F)), float>::value );
}

TEST_CASE(
	"minimum_functor should give a NaN when either floating point element is "
	"one",
	"[minimum_functor]"
)
{
	const minimum_functor minimum;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::isnan(minimum(nan, 1.0)) );
	CHECK( std::isnan(minimum(1.0, nan)) );
	CHECK( std::isnan(minimum(nan, -infinity)) );
	CHECK( std::isnan(minimum(-infinity, nan)) );
}
