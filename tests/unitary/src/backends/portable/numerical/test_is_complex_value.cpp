// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/is_complex_value.hpp>

#include "../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"is_complex_value should hold for the complex type of the standard "
	"library",
	"[is_complex_value]"
)
{
	CHECK( is_complex_value<std::complex<float>>::value );
	CHECK( is_complex_value<std::complex<double>>::value );
}

TEST_CASE(
	"is_complex_value should hold for a complex type of another library",
	"[is_complex_value]"
)
{
	using rexlib::test::stand_in_complex;

	CHECK( is_complex_value<stand_in_complex<float>>::value );
	CHECK( is_complex_value<stand_in_complex<double>>::value );
}

TEST_CASE(
	"is_complex_value should not hold for a real type",
	"[is_complex_value]"
)
{
	CHECK_FALSE( is_complex_value<bool>::value );
	CHECK_FALSE( is_complex_value<std::int8_t>::value );
	CHECK_FALSE( is_complex_value<std::uint64_t>::value );
	CHECK_FALSE( is_complex_value<float>::value );
	CHECK_FALSE( is_complex_value<double>::value );
}
