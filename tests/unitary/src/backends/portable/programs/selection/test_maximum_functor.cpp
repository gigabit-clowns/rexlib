// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/selection/maximum_functor.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"maximum_functor should take the larger of two integers",
	"[maximum_functor]"
)
{
	const maximum_functor maximum;

	CHECK( maximum(3, 7) == 7 );
	CHECK( maximum(7, 3) == 7 );
	CHECK( maximum(std::int8_t(-128), std::int8_t(127)) == 127 );
	CHECK( maximum(std::uint8_t(200), std::uint8_t(100)) == 200 );
	CHECK(
		maximum(std::uint64_t(0), std::numeric_limits<std::uint64_t>::max()) ==
		std::numeric_limits<std::uint64_t>::max()
	);
	CHECK(
		std::is_same<
			decltype(maximum(std::int8_t(1), std::int8_t(2))),
			std::int8_t
		>::value
	);
}

TEST_CASE(
	"maximum_functor should take the disjunction of two booleans",
	"[maximum_functor]"
)
{
	const maximum_functor maximum;

	CHECK( maximum(true, true) );
	CHECK( maximum(true, false) );
	CHECK( maximum(false, true) );
	CHECK_FALSE( maximum(false, false) );
}

TEST_CASE(
	"maximum_functor should take the larger of two floating point elements",
	"[maximum_functor]"
)
{
	const maximum_functor maximum;
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( maximum(1.5, -2.0) == 1.5 );
	CHECK( maximum(-2.0F, 1.5F) == 1.5F );
	CHECK( maximum(infinity, 1.0) == infinity );
	CHECK( maximum(-infinity, 1.0) == 1.0 );
	CHECK( std::is_same<decltype(maximum(1.0F, 2.0F)), float>::value );
}

TEST_CASE(
	"maximum_functor should give a NaN when either floating point element is "
	"one",
	"[maximum_functor]"
)
{
	const maximum_functor maximum;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( std::isnan(maximum(nan, 1.0)) );
	CHECK( std::isnan(maximum(1.0, nan)) );
	CHECK( std::isnan(maximum(nan, infinity)) );
	CHECK( std::isnan(maximum(infinity, nan)) );
}
