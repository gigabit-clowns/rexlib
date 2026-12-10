// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/compare/greater_equal_functor.hpp>

#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"greater_equal_functor should order integers",
	"[greater_equal_functor]"
)
{
	const greater_equal_functor greater_equal;

	CHECK( greater_equal(std::int8_t(1), std::int8_t(-1)) );
	CHECK( greater_equal(std::int32_t(3), std::int32_t(3)) );
	CHECK_FALSE( greater_equal(std::int64_t(-5), std::int64_t(4)) );
	CHECK( greater_equal(~std::uint64_t(0), std::uint64_t(0)) );
	CHECK(
		std::is_same<
			decltype(greater_equal(std::int8_t(1), std::int8_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"greater_equal_functor should order floating point elements and be false "
	"for a NaN",
	"[greater_equal_functor]"
)
{
	const greater_equal_functor greater_equal;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( greater_equal(1.5F, 1.0F) );
	CHECK( greater_equal(0.0, -0.0) );
	CHECK_FALSE( greater_equal(-infinity, infinity) );
	CHECK( greater_equal(infinity, std::numeric_limits<double>::max()) );
	CHECK_FALSE( greater_equal(nan, 1.0) );
	CHECK_FALSE( greater_equal(1.0, nan) );
	CHECK_FALSE( greater_equal(nan, nan) );
}

TEST_CASE(
	"greater_equal_functor should order booleans with true as the greater",
	"[greater_equal_functor]"
)
{
	const greater_equal_functor greater_equal;

	CHECK( greater_equal(true, true) );
	CHECK( greater_equal(true, false) );
	CHECK_FALSE( greater_equal(false, true) );
	CHECK( greater_equal(false, false) );
}
