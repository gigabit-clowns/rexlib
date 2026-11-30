// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/numerical/boolean_cast.hpp>

#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::cpu;

TEST_CASE(
	"boolean_cast should be true for an element that is not zero",
	"[boolean_cast]"
)
{
	CHECK( boolean_cast(true) );
	CHECK( boolean_cast(std::uint8_t(3)) );
	CHECK( boolean_cast(-1) );
	CHECK( boolean_cast(0.25F) );
	CHECK( boolean_cast(std::numeric_limits<double>::quiet_NaN()) );
}

TEST_CASE(
	"boolean_cast should be false for the zero of an element type",
	"[boolean_cast]"
)
{
	CHECK_FALSE( boolean_cast(false) );
	CHECK_FALSE( boolean_cast(std::uint8_t(0)) );
	CHECK_FALSE( boolean_cast(0) );
	CHECK_FALSE( boolean_cast(0.0) );
	CHECK_FALSE( boolean_cast(-0.0) );
}

TEST_CASE(
	"boolean_cast should be false for a complex element only when both of "
	"its parts are zero",
	"[boolean_cast]"
)
{
	CHECK_FALSE( boolean_cast(std::complex<float>(0.0F, 0.0F)) );
	CHECK( boolean_cast(std::complex<float>(1.0F, 0.0F)) );
	CHECK( boolean_cast(std::complex<float>(0.0F, 1.0F)) );
}
