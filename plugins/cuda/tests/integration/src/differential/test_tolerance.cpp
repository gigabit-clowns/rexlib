// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "tolerance.hpp"

#include <limits>
#include <stdexcept>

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


TEST_CASE(
	"make_within_magnitude should bound the distance in epsilons of a "
	"magnitude",
	"[tolerance][cpu]"
)
{
	const auto bound = tolerance::make_within_magnitude(3, 2.5);

	CHECK_FALSE( bound.is_exact() );
	CHECK( bound.is_relative_to_magnitude() );
	CHECK_FALSE( bound.is_relative_to_modulus() );
	CHECK( bound.get_epsilons() == 3 );
	CHECK( bound.get_magnitude() == 2.5 );
	CHECK( bound.describe() == "within 3 epsilons of 2.5" );
	CHECK_FALSE( tolerance().is_relative_to_magnitude() );
	CHECK_FALSE( tolerance::make_within_ulps(3).is_relative_to_magnitude() );
	CHECK_FALSE(
		tolerance::make_within_modulus(3).is_relative_to_magnitude()
	);
}

TEST_CASE(
	"make_within_magnitude should refuse a magnitude that is not positive "
	"and finite",
	"[tolerance][cpu]"
)
{
	CHECK_THROWS_AS(
		tolerance::make_within_magnitude(3, 0.0),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		tolerance::make_within_magnitude(3, -1.0),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		tolerance::make_within_magnitude(
			3,
			std::numeric_limits<double>::infinity()
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		tolerance::make_within_magnitude(
			3,
			std::numeric_limits<double>::quiet_NaN()
		),
		std::invalid_argument
	);
}
