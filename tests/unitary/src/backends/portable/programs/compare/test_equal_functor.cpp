// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/compare/equal_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"equal_functor should tell equal integers and booleans from different ones",
	"[equal_functor]"
)
{
	const equal_functor equal;

	CHECK( equal(std::int32_t(3), std::int32_t(3)) );
	CHECK_FALSE( equal(std::uint8_t(3), std::uint8_t(4)) );
	CHECK_FALSE( equal(std::int64_t(-1), std::int64_t(1)) );
	CHECK( equal(true, true) );
	CHECK_FALSE( equal(true, false) );
	CHECK(
		std::is_same<
			decltype(equal(std::int8_t(1), std::int8_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"equal_functor should compare floating point elements as IEEE 754 does",
	"[equal_functor]"
)
{
	const equal_functor equal;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( equal(1.5F, 1.5F) );
	CHECK( equal(0.0, -0.0) );
	CHECK( equal(infinity, infinity) );
	CHECK_FALSE( equal(infinity, -infinity) );
	CHECK_FALSE( equal(nan, nan) );
	CHECK_FALSE( equal(nan, 1.0) );
}

TEST_CASE(
	"equal_functor should compare both parts of complex elements",
	"[equal_functor]"
)
{
	const equal_functor equal;
	using standard = std::complex<double>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK( equal(standard(1.0, -2.0), standard(1.0, -2.0)) );
	CHECK_FALSE( equal(standard(1.0, -2.0), standard(1.0, 2.0)) );
	CHECK_FALSE( equal(standard(1.0, -2.0), standard(0.0, -2.0)) );
	CHECK( equal(stand_in(1.0, -2.0), stand_in(1.0, -2.0)) );
	CHECK_FALSE( equal(stand_in(1.0, -2.0), stand_in(1.0, 2.0)) );
}
