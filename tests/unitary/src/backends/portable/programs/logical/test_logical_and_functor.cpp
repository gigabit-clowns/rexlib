// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/logical/logical_and_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"logical_and_functor should read a number as true when it is not zero",
	"[logical_and_functor]"
)
{
	const logical_and_functor logical_and;
	const auto nan = std::numeric_limits<float>::quiet_NaN();

	CHECK( logical_and(std::int32_t(2), std::int32_t(-1)) );
	CHECK_FALSE( logical_and(std::uint8_t(200), std::uint8_t(0)) );
	CHECK_FALSE( logical_and(std::int64_t(0), std::int64_t(7)) );
	CHECK_FALSE( logical_and(std::int8_t(0), std::int8_t(0)) );
	CHECK( logical_and(0.5F, nan) );
	CHECK_FALSE( logical_and(-0.0, 1.0) );
	CHECK_FALSE( logical_and(0.0, -0.0) );
	CHECK(
		std::is_same<
			decltype(logical_and(std::int32_t(2), std::int32_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"logical_and_functor should be true for two booleans when both are",
	"[logical_and_functor]"
)
{
	const logical_and_functor logical_and;

	CHECK( logical_and(true, true) );
	CHECK_FALSE( logical_and(true, false) );
	CHECK_FALSE( logical_and(false, true) );
	CHECK_FALSE( logical_and(false, false) );
}

TEST_CASE(
	"logical_and_functor should read a complex element as false only at the "
	"origin",
	"[logical_and_functor]"
)
{
	const logical_and_functor logical_and;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<float>;

	CHECK( logical_and(standard(0.0F, 1.0F), standard(1.0F, 0.0F)) );
	CHECK_FALSE( logical_and(standard(0.0F, 1.0F), standard(0.0F, 0.0F)) );
	CHECK_FALSE( logical_and(standard(0.0F, 0.0F), standard(0.0F, 0.0F)) );
	CHECK( logical_and(stand_in(0.0F, 1.0F), stand_in(1.0F, 0.0F)) );
	CHECK_FALSE( logical_and(stand_in(0.0F, 1.0F), stand_in(0.0F, 0.0F)) );
	CHECK_FALSE( logical_and(stand_in(0.0F, 0.0F), stand_in(0.0F, 0.0F)) );
}
