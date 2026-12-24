// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <config.hpp>
#include <em/programs/alignment/ctf_transfer_rows_launchers.hpp>
#include <em/skeletons/central_slice/slice_likelihood_statistic.hpp>
#include <em/skeletons/central_slice/slice_matching_launchers.hpp>
#include <em/skeletons/central_slice/slice_matching_layout.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <array>
#include <cstddef>

using namespace rexlib;
using cuda::measure_likelihood_scratch;
using cuda::slice_matching_launchers;
using cuda::slice_likelihood_statistic;

namespace
{

const std::array<numerical_type, 2> real_types = {{
	numerical_type::float32,
	numerical_type::float64
}};

/// Types the scores of a matching do not have.
const std::array<numerical_type, 4> other_types = {{
	numerical_type::complex_float32,
	numerical_type::complex_float64,
	numerical_type::int32,
	numerical_type::uint8
}};

} // anonymous namespace

TEST_CASE(
	"the stages of a slice matching should be those of the two real types",
	"[alignment][launch_table]"
)
{
	for (const auto type : real_types)
	{
		const auto *stages = slice_matching_launchers::find(type);

		REQUIRE( stages != nullptr );
		CHECK( stages->shells != nullptr );
		CHECK( stages->uses != nullptr );
		CHECK( stages->phases != nullptr );
	}
	CHECK(
		slice_matching_launchers::find(numerical_type::float32)->uses !=
		slice_matching_launchers::find(numerical_type::float64)->uses
	);

	for (const auto type : other_types)
	{
		CHECK( slice_matching_launchers::find(type) == nullptr );
	}
}

TEST_CASE(
	"the extractions of a slice matching should be those of each window "
	"and tap count, for the two real types",
	"[alignment][launch_table]"
)
{
	using em::gridding_profile;
	for (const auto type : real_types)
	{
		const auto find = [type] (gridding_profile profile, std::size_t taps)
		{
			return slice_matching_launchers::find_extract(type, profile, taps);
		};

		SECTION( "the box and the triangle" )
		{
			CHECK( find(gridding_profile::box, 1) != nullptr );
			CHECK( find(gridding_profile::triangle, 2) != nullptr );
			CHECK(
				find(gridding_profile::box, 1) !=
				find(gridding_profile::triangle, 2)
			);
		}

		SECTION( "every tap count of a Kaiser-Bessel window" )
		{
			for (
				std::size_t taps = 1;
				taps <= REXLIB_CUDA_MAX_WINDOW_TAPS;
				++taps
			)
			{
				INFO( taps );
				CHECK( find(gridding_profile::kaiser_bessel, taps) != nullptr );
				if (taps > 1)
				{
					CHECK(
						find(gridding_profile::kaiser_bessel, taps) !=
						find(gridding_profile::kaiser_bessel, taps - 1)
					);
				}
			}
		}

		SECTION( "none for a tap count a window does not have" )
		{
			CHECK( find(gridding_profile::box, 2) == nullptr );
			CHECK( find(gridding_profile::triangle, 1) == nullptr );
			CHECK( find(gridding_profile::kaiser_bessel, 0) == nullptr );
			CHECK(
				find(
					gridding_profile::kaiser_bessel,
					REXLIB_CUDA_MAX_WINDOW_TAPS + 1
				) == nullptr
			);
		}
	}

	for (const auto type : other_types)
	{
		CHECK(
			slice_matching_launchers::find_extract(
				type, gridding_profile::triangle, 2
			) == nullptr
		);
	}
}

TEST_CASE(
	"the extraction of a slice matching with coarse weights should be "
	"one of its own",
	"[alignment][launch_table]"
)
{
	using em::gridding_profile;
	const auto coarse = slice_matching_launchers::get_coarse_extract();

	REQUIRE( coarse != nullptr );
	CHECK(
		coarse != slice_matching_launchers::find_extract(
			numerical_type::float32, gridding_profile::triangle, 2
		)
	);
	CHECK(
		coarse != slice_matching_launchers::find_extract(
			numerical_type::float64, gridding_profile::triangle, 2
		)
	);
}

TEST_CASE(
	"the stages of the score should be those of the two real types",
	"[alignment][launch_table]"
)
{
	for (const auto type : real_types)
	{
		const auto *stages = slice_likelihood_statistic::find(type);

		REQUIRE( stages != nullptr );
		CHECK( stages->run != nullptr );
		CHECK( stages->finish != nullptr );
		CHECK( stages->runs.measure == &measure_likelihood_scratch );
		CHECK_FALSE( stages->runs.takes_kept_columns );
	}
	CHECK(
		slice_likelihood_statistic::find(numerical_type::float32)->run !=
		slice_likelihood_statistic::find(numerical_type::float64)->run
	);

	for (const auto type : other_types)
	{
		CHECK( slice_likelihood_statistic::find(type) == nullptr );
	}
}

TEST_CASE(
	"the tiles of the score should be those of its real type, by ascending "
	"rows",
	"[alignment][launch_table]"
)
{
	const auto single =
		slice_likelihood_statistic::find(numerical_type::float32)->runs.tiles;
	REQUIRE( single.size() == 3 );
	CHECK( single[0].rows == 8 );
	CHECK( single[0].columns == 128 );
	CHECK( single[1].rows == 32 );
	CHECK( single[1].columns == 128 );
	CHECK( single[2].rows == 128 );
	CHECK( single[2].columns == 64 );

	const auto wide =
		slice_likelihood_statistic::find(numerical_type::float64)->runs.tiles;
	REQUIRE( wide.size() == 1 );
	CHECK( wide[0].rows == 32 );
	CHECK( wide[0].columns == 64 );
}

TEST_CASE(
	"the row sides of the CTF transfer should be those of the two real "
	"types",
	"[alignment][launch_table]"
)
{
	using cuda::ctf_transfer_rows_launchers;
	for (const auto type : real_types)
	{
		CHECK( ctf_transfer_rows_launchers::find(type) != nullptr );
	}
	CHECK(
		ctf_transfer_rows_launchers::find(numerical_type::float32) !=
		ctf_transfer_rows_launchers::find(numerical_type::float64)
	);
	for (const auto type : other_types)
	{
		CHECK( ctf_transfer_rows_launchers::find(type) == nullptr );
	}
}
