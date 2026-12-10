// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/compare/not_equal_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"not_equal_functor should tell different integers and booleans from equal "
	"ones",
	"[not_equal_functor]"
)
{
	const not_equal_functor not_equal;

	CHECK_FALSE( not_equal(std::int32_t(3), std::int32_t(3)) );
	CHECK( not_equal(std::uint8_t(3), std::uint8_t(4)) );
	CHECK( not_equal(std::int64_t(-1), std::int64_t(1)) );
	CHECK_FALSE( not_equal(true, true) );
	CHECK( not_equal(true, false) );
	CHECK(
		std::is_same<
			decltype(not_equal(std::int8_t(1), std::int8_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"not_equal_functor should compare floating point elements as IEEE 754 does",
	"[not_equal_functor]"
)
{
	const not_equal_functor not_equal;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK_FALSE( not_equal(1.5F, 1.5F) );
	CHECK_FALSE( not_equal(0.0, -0.0) );
	CHECK_FALSE( not_equal(infinity, infinity) );
	CHECK( not_equal(infinity, -infinity) );
	CHECK( not_equal(nan, nan) );
	CHECK( not_equal(nan, 1.0) );
}

TEST_CASE(
	"not_equal_functor should compare both parts of complex elements",
	"[not_equal_functor]"
)
{
	const not_equal_functor not_equal;
	using standard = std::complex<double>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK_FALSE( not_equal(standard(1.0, -2.0), standard(1.0, -2.0)) );
	CHECK( not_equal(standard(1.0, -2.0), standard(1.0, 2.0)) );
	CHECK( not_equal(standard(1.0, -2.0), standard(0.0, -2.0)) );
	CHECK_FALSE( not_equal(stand_in(1.0, -2.0), stand_in(1.0, -2.0)) );
	CHECK( not_equal(stand_in(1.0, -2.0), stand_in(1.0, 2.0)) );
}
