// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <em/programs/spectrum/resize_half_spectrum_2d_launchers.hpp>
#include <em/programs/spectrum/translate_half_spectrum_2d_launchers.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>

#include <vector>

using namespace rexlib;

TEST_CASE(
	"the launchers of translate_half_spectrum_2d should be those of the "
	"types it takes",
	"[spectrum][launch_table]"
)
{
	// The spectrum of an image of 4 by 4 pixels and its shift.
	const auto count = cuda::check_launch_table_of_inputs(
		em::translate_half_spectrum_2d_operation(),
		cuda::translate_half_spectrum_2d_launchers::get(),
		[] (numerical_type pivot)
		{
			// The complex type of the pivot, or the pivot where it has none.
			const auto spectrum = make_complex(pivot);
			return std::vector<numerical_type>{
				spectrum == numerical_type::unknown ? pivot : spectrum,
				pivot
			};
		},
		{ { 4, 3 }, { 2 } }
	);

	// Shifts of float32 and float64.
	CHECK( count == 2 );
}

TEST_CASE(
	"the launchers of resize_half_spectrum_2d should be those of the types "
	"it takes",
	"[spectrum][launch_table]"
)
{
	// The spectrum of an image of 4 by 4 pixels, resized to 6.
	const auto count = cuda::check_launch_table(
		em::resize_half_spectrum_2d_operation(6),
		cuda::resize_half_spectrum_2d_launchers::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>{ pivot };
		},
		{ 4, 3 }
	);

	// The three complex types: elements are copied as they are stored.
	CHECK( count == 3 );
}
