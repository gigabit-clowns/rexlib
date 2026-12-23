// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/divmod_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

using namespace rexlib::portable;

TEST_CASE(
	"divmod_functor should return the quotient rounded down and then "
	"the remainder",
	"[divmod_functor]"
)
{
	const divmod_functor divmod;

	CHECK( divmod(7, 3) == std::make_pair(2, 1) );
	CHECK( divmod(-7, 3) == std::make_pair(-3, 2) );
	CHECK( divmod(7, -3) == std::make_pair(-3, -2) );
	CHECK( divmod(-7.5, 2.0) == std::make_pair(-4.0, 0.5) );
	CHECK( divmod(7.5F, -2.0F) == std::make_pair(-4.0F, -0.5F) );
}

TEST_CASE(
	"divmod_functor should return both results in the type of the "
	"elements",
	"[divmod_functor]"
)
{
	const divmod_functor divmod;
	const auto result = divmod(std::uint8_t(200), std::uint8_t(7));

	CHECK(
		std::is_same<
			decltype(result),
			const std::pair<std::uint8_t, std::uint8_t>
		>::value
	);
	CHECK( result.first == std::uint8_t(28) );
	CHECK( result.second == std::uint8_t(4) );
}

TEST_CASE(
	"divmod_functor should define both results for every integer divisor",
	"[divmod_functor]"
)
{
	const divmod_functor divmod;
	const auto lowest = std::numeric_limits<std::int32_t>::lowest();

	CHECK( divmod(-7, 0) == std::make_pair(0, 0) );
	CHECK(
		divmod(lowest, std::int32_t(-1)) ==
		std::make_pair(lowest, std::int32_t(0))
	);
}
