// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/logical/logical_or_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"logical_or_functor should read a number as true when it is not zero",
	"[logical_or_functor]"
)
{
	const logical_or_functor logical_or;
	const auto nan = std::numeric_limits<float>::quiet_NaN();

	CHECK( logical_or(std::int32_t(2), std::int32_t(-1)) );
	CHECK( logical_or(std::uint8_t(200), std::uint8_t(0)) );
	CHECK( logical_or(std::int64_t(0), std::int64_t(7)) );
	CHECK_FALSE( logical_or(std::int8_t(0), std::int8_t(0)) );
	CHECK( logical_or(0.5F, nan) );
	CHECK( logical_or(-0.0, 1.0) );
	CHECK_FALSE( logical_or(0.0, -0.0) );
	CHECK(
		std::is_same<
			decltype(logical_or(std::int32_t(2), std::int32_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"logical_or_functor should be true for two booleans when either is",
	"[logical_or_functor]"
)
{
	const logical_or_functor logical_or;

	CHECK( logical_or(true, true) );
	CHECK( logical_or(true, false) );
	CHECK( logical_or(false, true) );
	CHECK_FALSE( logical_or(false, false) );
}

TEST_CASE(
	"logical_or_functor should read a complex element as false only at the "
	"origin",
	"[logical_or_functor]"
)
{
	const logical_or_functor logical_or;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<float>;

	CHECK( logical_or(standard(0.0F, 1.0F), standard(1.0F, 0.0F)) );
	CHECK( logical_or(standard(0.0F, 1.0F), standard(0.0F, 0.0F)) );
	CHECK_FALSE( logical_or(standard(0.0F, 0.0F), standard(0.0F, 0.0F)) );
	CHECK( logical_or(stand_in(0.0F, 1.0F), stand_in(1.0F, 0.0F)) );
	CHECK( logical_or(stand_in(0.0F, 1.0F), stand_in(0.0F, 0.0F)) );
	CHECK_FALSE( logical_or(stand_in(0.0F, 0.0F), stand_in(0.0F, 0.0F)) );
}
