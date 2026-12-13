// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>

#include <limits>
#include <stdexcept>
#include <vector>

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

TEST_CASE(
	"make_within_distances should work the distances out from the inputs",
	"[tolerance][cpu]"
)
{
	std::size_t seen = 0;
	const auto bound = tolerance::make_within_distances(
		[&seen] (rexlib::span<const rexlib::const_array_ref> inputs)
		{
			seen = inputs.size();
			return std::vector<double>{ 0.5, 0.0 };
		}
	);

	CHECK_FALSE( bound.is_exact() );
	CHECK( bound.is_within_distances() );
	CHECK_FALSE( bound.is_relative_to_modulus() );
	CHECK_FALSE( bound.is_relative_to_magnitude() );
	CHECK( bound.describe() == "within a distance per element" );
	CHECK(
		bound.measure_distances(
			rexlib::span<const rexlib::const_array_ref>()
		) == std::vector<double>{ 0.5, 0.0 }
	);
	CHECK( seen == 0 );
	CHECK_FALSE( tolerance().is_within_distances() );
	CHECK_FALSE( tolerance::make_within_ulps(3).is_within_distances() );
	CHECK_THROWS_AS(
		tolerance::make_within_distances(tolerance::distance_function()),
		std::invalid_argument
	);
}

TEST_CASE(
	"tolerance should leave the special values of a bound unspecified on "
	"request, and refuse to for an exact one",
	"[tolerance][cpu]"
)
{
	const auto bound =
		tolerance::make_within_ulps(3).with_unspecified_special_values();

	CHECK( bound.has_unspecified_special_values() );
	CHECK( bound.get_ulps() == 3 );
	CHECK(
		bound.describe() == "within 3 ULP, with the special values unspecified"
	);
	CHECK_FALSE(
		tolerance::make_within_ulps(3).has_unspecified_special_values()
	);
	CHECK_FALSE( tolerance().has_unspecified_special_values() );
	CHECK_THROWS_AS(
		tolerance().with_unspecified_special_values(),
		std::invalid_argument
	);
}
