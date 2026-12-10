// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/compare/less_equal_functor.hpp>

#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"less_equal_functor should order integers",
	"[less_equal_functor]"
)
{
	const less_equal_functor less_equal;

	CHECK_FALSE( less_equal(std::int8_t(1), std::int8_t(-1)) );
	CHECK( less_equal(std::int32_t(3), std::int32_t(3)) );
	CHECK( less_equal(std::int64_t(-5), std::int64_t(4)) );
	CHECK_FALSE( less_equal(~std::uint64_t(0), std::uint64_t(0)) );
	CHECK(
		std::is_same<
			decltype(less_equal(std::int8_t(1), std::int8_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"less_equal_functor should order floating point elements and be false for "
	"a NaN",
	"[less_equal_functor]"
)
{
	const less_equal_functor less_equal;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK_FALSE( less_equal(1.5F, 1.0F) );
	CHECK( less_equal(0.0, -0.0) );
	CHECK( less_equal(-infinity, infinity) );
	CHECK_FALSE( less_equal(infinity, std::numeric_limits<double>::max()) );
	CHECK_FALSE( less_equal(nan, 1.0) );
	CHECK_FALSE( less_equal(1.0, nan) );
	CHECK_FALSE( less_equal(nan, nan) );
}

TEST_CASE(
	"less_equal_functor should order booleans with true as the greater",
	"[less_equal_functor]"
)
{
	const less_equal_functor less_equal;

	CHECK( less_equal(true, true) );
	CHECK_FALSE( less_equal(true, false) );
	CHECK( less_equal(false, true) );
	CHECK( less_equal(false, false) );
}
