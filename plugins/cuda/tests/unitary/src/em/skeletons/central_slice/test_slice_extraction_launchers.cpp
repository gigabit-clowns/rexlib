// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <config.hpp>
#include <em/skeletons/central_slice/slice_extraction_launchers.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib;

namespace
{

/// The kernels of a window, checked against the types of an extraction.
void check_table(
	const em::gridding_window &window,
	const cuda::slice_extraction_launchers::table_type &table
)
{
	// A volume of 8, three transforms, the radial weights of a slice of 4.
	const auto count = cuda::check_launch_table_of_inputs(
		em::extract_slices_operation(4, window),
		table,
		[] (numerical_type pivot)
		{
			const auto complex = pivot == numerical_type::float32
				? numerical_type::complex_float32
				: numerical_type::complex_float64;
			return std::vector<numerical_type>{ complex, pivot, pivot };
		},
		{ { 8, 8, 5 }, { 3, 3, 4 }, { 3 } }
	);

	// float32 and float64.
	CHECK( count == 2 );
}

/// The kernels of a window and tap count.
void check_window(const em::gridding_window &window, std::size_t tap_count)
{
	const auto *table = cuda::slice_extraction_launchers::find(
		window.get_profile(),
		tap_count
	);
	REQUIRE( table != nullptr );
	check_table(window, *table);
}

} // anonymous namespace

TEST_CASE(
	"the launchers of extract_slices should be those of the types it takes, "
	"for each window and tap count",
	"[projection][launch_table]"
)
{
	SECTION( "the box and the triangle" )
	{
		check_window(em::gridding_window::nearest(), 1);
		check_window(em::gridding_window::linear(), 2);
	}

	SECTION( "every tap count of a Kaiser-Bessel window" )
	{
		for (std::size_t taps = 1; taps <= REXLIB_CUDA_MAX_WINDOW_TAPS; ++taps)
		{
			INFO( taps );
			// ceil(2 w) = taps.
			check_window(
				em::gridding_window::kaiser_bessel(
					static_cast<double>(taps) / 2.0,
					2.0
				),
				taps
			);
		}
	}

	SECTION( "the linear window with coarse weights" )
	{
		check_table(
			em::gridding_window::linear(),
			cuda::slice_extraction_launchers::get_coarse()
		);
	}

	SECTION( "no kernels for a tap count a window does not have" )
	{
		using cuda::slice_extraction_launchers;
		CHECK( slice_extraction_launchers::find(em::gridding_profile::box, 2) ==
			nullptr );
		CHECK( slice_extraction_launchers::find(
			em::gridding_profile::triangle, 1) == nullptr );
		CHECK( slice_extraction_launchers::find(
			em::gridding_profile::kaiser_bessel, 0) == nullptr );
		CHECK( slice_extraction_launchers::find(
			em::gridding_profile::kaiser_bessel,
			REXLIB_CUDA_MAX_WINDOW_TAPS + 1) == nullptr );
	}
}
