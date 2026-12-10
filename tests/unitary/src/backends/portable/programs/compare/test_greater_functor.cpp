// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/compare/greater_functor.hpp>

#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"greater_functor should order integers",
	"[greater_functor]"
)
{
	const greater_functor greater;

	CHECK( greater(std::int8_t(1), std::int8_t(-1)) );
	CHECK_FALSE( greater(std::int32_t(3), std::int32_t(3)) );
	CHECK_FALSE( greater(std::int64_t(-5), std::int64_t(4)) );
	CHECK( greater(~std::uint64_t(0), std::uint64_t(0)) );
	CHECK(
		std::is_same<
			decltype(greater(std::int8_t(1), std::int8_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"greater_functor should order floating point elements and be false for a "
	"NaN",
	"[greater_functor]"
)
{
	const greater_functor greater;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( greater(1.5F, 1.0F) );
	CHECK_FALSE( greater(0.0, -0.0) );
	CHECK_FALSE( greater(-infinity, infinity) );
	CHECK( greater(infinity, std::numeric_limits<double>::max()) );
	CHECK_FALSE( greater(nan, 1.0) );
	CHECK_FALSE( greater(1.0, nan) );
	CHECK_FALSE( greater(nan, nan) );
}

TEST_CASE(
	"greater_functor should order booleans with true as the greater",
	"[greater_functor]"
)
{
	const greater_functor greater;

	CHECK_FALSE( greater(true, true) );
	CHECK( greater(true, false) );
	CHECK_FALSE( greater(false, true) );
	CHECK_FALSE( greater(false, false) );
}
