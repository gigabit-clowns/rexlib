// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../differential/tolerance.hpp"
#include "precision_tolerances.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

using namespace rexlib;
using rexlib::cuda::make_tolerances_by_precision;
using rexlib::cuda::tolerance;

TEST_CASE(
	"make_tolerances_by_precision should give each output the tolerance of "
	"the precision of the type",
	"[precision_tolerances][cpu]"
)
{
	const auto make_tolerances = make_tolerances_by_precision(
		2,
		{
			tolerance::make_within_ulps(1),
			tolerance::make_within_ulps(2),
			tolerance::make_within_ulps(3),
		},
		{
			tolerance::make_within_modulus(4),
			tolerance::make_within_modulus(5),
			tolerance::make_within_modulus(6),
		}
	);

	const auto half = make_tolerances(numerical_type::float16);
	const auto single = make_tolerances(numerical_type::float32);
	const auto double_precision = make_tolerances(numerical_type::float64);
	const auto complex_half = make_tolerances(numerical_type::complex_float16);
	const auto complex_single = make_tolerances(numerical_type::complex_float32);
	const auto complex_double = make_tolerances(numerical_type::complex_float64);

	REQUIRE( half.size() == 2 );
	CHECK( half[0].get_ulps() == 1 );
	CHECK( half[1].get_ulps() == 1 );
	CHECK( single[1].get_ulps() == 2 );
	CHECK( double_precision[0].get_ulps() == 3 );
	REQUIRE( complex_half.size() == 2 );
	CHECK( complex_half[0].is_relative_to_modulus() );
	CHECK( complex_half[1].get_epsilons() == 4 );
	CHECK( complex_single[0].get_epsilons() == 5 );
	CHECK( complex_double[1].get_epsilons() == 6 );
}

TEST_CASE(
	"make_tolerances_by_precision should be exact for the types that are "
	"neither floating point nor complex, and for complex ones unless told",
	"[precision_tolerances][cpu]"
)
{
	const auto make_tolerances = make_tolerances_by_precision(
		1,
		{
			tolerance::make_within_ulps(1),
			tolerance::make_within_ulps(1),
			tolerance::make_within_ulps(1),
		}
	);

	for (const auto type : {
		numerical_type::boolean,
		numerical_type::char8,
		numerical_type::int32,
		numerical_type::uint64,
		numerical_type::complex_float16,
		numerical_type::complex_float32,
		numerical_type::complex_float64,
	})
	{
		const auto tolerances = make_tolerances(type);

		REQUIRE( tolerances.size() == 1 );
		CHECK( tolerances[0].is_exact() );
	}
}
