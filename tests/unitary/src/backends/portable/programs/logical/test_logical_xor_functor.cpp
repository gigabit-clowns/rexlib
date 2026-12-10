// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/logical/logical_xor_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"logical_xor_functor should read a number as true when it is not zero",
	"[logical_xor_functor]"
)
{
	const logical_xor_functor logical_xor;
	const auto nan = std::numeric_limits<float>::quiet_NaN();

	CHECK_FALSE( logical_xor(std::int32_t(2), std::int32_t(-1)) );
	CHECK( logical_xor(std::uint8_t(200), std::uint8_t(0)) );
	CHECK( logical_xor(std::int64_t(0), std::int64_t(7)) );
	CHECK_FALSE( logical_xor(std::int8_t(0), std::int8_t(0)) );
	CHECK_FALSE( logical_xor(0.5F, nan) );
	CHECK( logical_xor(-0.0, 1.0) );
	CHECK_FALSE( logical_xor(0.0, -0.0) );
	CHECK(
		std::is_same<
			decltype(logical_xor(std::int32_t(2), std::int32_t(1))),
			bool
		>::value
	);
}

TEST_CASE(
	"logical_xor_functor should be true for two booleans when exactly one is",
	"[logical_xor_functor]"
)
{
	const logical_xor_functor logical_xor;

	CHECK_FALSE( logical_xor(true, true) );
	CHECK( logical_xor(true, false) );
	CHECK( logical_xor(false, true) );
	CHECK_FALSE( logical_xor(false, false) );
}

TEST_CASE(
	"logical_xor_functor should read a complex element as false only at the "
	"origin",
	"[logical_xor_functor]"
)
{
	const logical_xor_functor logical_xor;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<float>;

	CHECK_FALSE( logical_xor(standard(0.0F, 1.0F), standard(1.0F, 0.0F)) );
	CHECK( logical_xor(standard(0.0F, 1.0F), standard(0.0F, 0.0F)) );
	CHECK_FALSE( logical_xor(standard(0.0F, 0.0F), standard(0.0F, 0.0F)) );
	CHECK_FALSE( logical_xor(stand_in(0.0F, 1.0F), stand_in(1.0F, 0.0F)) );
	CHECK( logical_xor(stand_in(0.0F, 1.0F), stand_in(0.0F, 0.0F)) );
	CHECK_FALSE( logical_xor(stand_in(0.0F, 0.0F), stand_in(0.0F, 0.0F)) );
}
