// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "tolerance.hpp"

using rexlib::cuda::tolerance;

TEST_CASE(
	"tolerance should be exact by default",
	"[tolerance][cpu]"
)
{
	const tolerance bound;

	CHECK( bound.is_exact() );
	CHECK( bound.describe() == "exact" );
}

TEST_CASE(
	"make_within_ulps should bound the distance in units in the last place",
	"[tolerance][cpu]"
)
{
	const auto bound = tolerance::make_within_ulps(3);
	const auto zero = tolerance::make_within_ulps(0);

	CHECK_FALSE( bound.is_exact() );
	CHECK( bound.get_ulps() == 3 );
	CHECK( bound.describe() == "within 3 ULP" );
	CHECK_FALSE( zero.is_exact() );
}

TEST_CASE(
	"make_within_modulus should bound the distance in epsilons of the "
	"modulus",
	"[tolerance][cpu]"
)
{
	const auto bound = tolerance::make_within_modulus(3);

	CHECK_FALSE( bound.is_exact() );
	CHECK( bound.is_relative_to_modulus() );
	CHECK( bound.get_epsilons() == 3 );
	CHECK( bound.describe() == "within 3 epsilons of the modulus" );
	CHECK_FALSE( tolerance().is_relative_to_modulus() );
	CHECK_FALSE( tolerance::make_within_ulps(3).is_relative_to_modulus() );
}

