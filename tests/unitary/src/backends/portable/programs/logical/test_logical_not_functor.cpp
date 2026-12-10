// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/logical/logical_not_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"logical_not_functor should be true for a number that is zero",
	"[logical_not_functor]"
)
{
	const logical_not_functor logical_not;
	const auto nan = std::numeric_limits<float>::quiet_NaN();

	CHECK( logical_not(std::int32_t(0)) );
	CHECK_FALSE( logical_not(std::uint8_t(200)) );
	CHECK_FALSE( logical_not(std::int64_t(-1)) );
	CHECK( logical_not(-0.0) );
	CHECK_FALSE( logical_not(0.5F) );
	CHECK_FALSE( logical_not(nan) );
	CHECK( std::is_same<decltype(logical_not(std::int32_t(0))), bool>::value );
}

TEST_CASE(
	"logical_not_functor should negate a boolean",
	"[logical_not_functor]"
)
{
	const logical_not_functor logical_not;

	CHECK_FALSE( logical_not(true) );
	CHECK( logical_not(false) );
}

TEST_CASE(
	"logical_not_functor should be true for a complex element only at the "
	"origin",
	"[logical_not_functor]"
)
{
	const logical_not_functor logical_not;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<float>;

	CHECK( logical_not(standard(0.0F, 0.0F)) );
	CHECK_FALSE( logical_not(standard(0.0F, 1.0F)) );
	CHECK_FALSE( logical_not(standard(1.0F, 0.0F)) );
	CHECK( logical_not(stand_in(0.0F, 0.0F)) );
	CHECK_FALSE( logical_not(stand_in(0.0F, 1.0F)) );
}
