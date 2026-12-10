// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/compare/less_functor.hpp>

#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"less_functor should order integers",
	"[less_functor]"
)
{
	const less_functor less;

	CHECK_FALSE( less(std::int8_t(1), std::int8_t(-1)) );
	CHECK_FALSE( less(std::int32_t(3), std::int32_t(3)) );
	CHECK( less(std::int64_t(-5), std::int64_t(4)) );
	CHECK_FALSE( less(~std::uint64_t(0), std::uint64_t(0)) );
	CHECK(
		std::is_same<
			decltype(less(std::int8_t(1), std::int8_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"less_functor should order floating point elements and be false for a NaN",
	"[less_functor]"
)
{
	const less_functor less;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK_FALSE( less(1.5F, 1.0F) );
	CHECK_FALSE( less(0.0, -0.0) );
	CHECK( less(-infinity, infinity) );
	CHECK_FALSE( less(infinity, std::numeric_limits<double>::max()) );
	CHECK_FALSE( less(nan, 1.0) );
	CHECK_FALSE( less(1.0, nan) );
	CHECK_FALSE( less(nan, nan) );
}

TEST_CASE(
	"less_functor should order booleans with true as the greater",
	"[less_functor]"
)
{
	const less_functor less;

	CHECK_FALSE( less(true, true) );
	CHECK_FALSE( less(true, false) );
	CHECK( less(false, true) );
	CHECK_FALSE( less(false, false) );
}
