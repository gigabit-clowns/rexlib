// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/divide_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"divide_functor should round the quotient of two integers towards "
	"zero",
	"[divide_functor]"
)
{
	const divide_functor divide;

	CHECK( divide(7, 2) == 3 );
	CHECK( divide(-7, 2) == -3 );
	CHECK( divide(std::int8_t(-128), std::int8_t(3)) == std::int8_t(-42) );
	CHECK( divide(std::uint8_t(200), std::uint8_t(7)) == std::uint8_t(28) );
	CHECK( divide(std::uint64_t(9), std::uint64_t(10)) == 0U );
}

TEST_CASE(
	"divide_functor should divide two floating point elements",
	"[divide_functor]"
)
{
	const divide_functor divide;

	CHECK( divide(1.0F, 4.0F) == 0.25F );
	CHECK( divide(-7.0, 2.0) == -3.5 );
}

TEST_CASE(
	"divide_functor should divide a floating point element by zero as "
	"IEEE 754 does",
	"[divide_functor]"
)
{
	const divide_functor divide;
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( divide(1.0, 0.0) == infinity );
	CHECK( divide(-1.0, 0.0) == -infinity );
	CHECK( std::isnan(divide(0.0F, 0.0F)) );
}

TEST_CASE(
	"divide_functor should divide two complex elements",
	"[divide_functor]"
)
{
	const divide_functor divide;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// (4 + 2i) / 2i = 1 - 2i
	CHECK(
		divide(standard(4.0F, 2.0F), standard(0.0F, 2.0F)) ==
		standard(1.0F, -2.0F)
	);
	CHECK(
		divide(stand_in(4.0, 2.0), stand_in(0.0, 2.0)) == stand_in(1.0, -2.0)
	);
}

TEST_CASE(
	"divide_functor should give zero for an integer divided by zero, and "
	"wrap the lowest one divided by minus one",
	"[divide_functor]"
)
{
	const divide_functor divide;
	const auto lowest = std::numeric_limits<std::int32_t>::lowest();

	CHECK( divide(7, 0) == 0 );
	CHECK( divide(std::uint64_t(7), std::uint64_t(0)) == 0U );
	CHECK( divide(lowest, std::int32_t(-1)) == lowest );
}

TEST_CASE(
	"divide_functor should divide each part of a complex element by a real "
	"one",
	"[divide_functor]"
)
{
	const divide_functor divide;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;
	const auto infinity = std::numeric_limits<float>::infinity();

	CHECK( divide(standard(3.0F, -6.0F), 2.0F) == standard(1.5F, -3.0F) );
	CHECK( divide(stand_in(3.0, -6.0), 2.0) == stand_in(1.5, -3.0) );
	CHECK(
		divide(standard(infinity, 1.0F), 2.0F) == standard(infinity, 0.5F)
	);
	CHECK(
		divide(standard(1.0F, -1.0F), 0.0F) == standard(infinity, -infinity)
	);
}
