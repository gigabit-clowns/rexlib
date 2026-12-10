// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/power/square_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"square_functor should multiply an integer by itself",
	"[square_functor]"
)
{
	const square_functor square;

	CHECK( square(7) == 49 );
	CHECK( square(std::int8_t(-5)) == 25 );
	CHECK( square(std::uint64_t(4000000000)) == 16000000000000000000U );
	CHECK(
		std::is_same<decltype(square(std::int8_t(2))), std::int8_t>::value
	);
}

TEST_CASE(
	"square_functor should wrap the square of an integer to its type",
	"[square_functor]"
)
{
	const square_functor square;

	CHECK( square(std::int8_t(12)) == -112 );
	CHECK( square(std::uint16_t(65535)) == 1 );
	CHECK( square(std::numeric_limits<std::int32_t>::max()) == 1 );
	CHECK( square(std::numeric_limits<std::int32_t>::min()) == 0 );
	CHECK( square(std::numeric_limits<std::uint32_t>::max()) == 1U );
	CHECK( square(std::numeric_limits<std::int64_t>::max()) == 1 );
	CHECK( square(std::numeric_limits<std::int64_t>::min()) == 0 );
	CHECK( square(std::numeric_limits<std::uint64_t>::max()) == 1U );
}

TEST_CASE(
	"square_functor should multiply a floating point element by itself",
	"[square_functor]"
)
{
	const square_functor square;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( square(1.5) == 2.25 );
	CHECK( square(-3.0F) == 9.0F );
	CHECK( square(-infinity) == infinity );
	CHECK( std::isnan(square(nan)) );
	CHECK( std::is_same<decltype(square(1.0F)), float>::value );
}

TEST_CASE(
	"square_functor should multiply a complex element by itself",
	"[square_functor]"
)
{
	const square_functor square;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// (1 + 2i)^2 = -3 + 4i
	CHECK( square(standard(1.0F, 2.0F)) == standard(-3.0F, 4.0F) );
	CHECK( square(stand_in(1.0, 2.0)) == stand_in(-3.0, 4.0) );
}
