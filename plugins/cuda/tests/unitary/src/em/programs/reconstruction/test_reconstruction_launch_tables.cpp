// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <em/programs/reconstruction/correct_gridding_3d_launchers.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>

#include <vector>

using namespace rexlib;

TEST_CASE(
	"the launchers of correct_gridding_3d should be those of the types it "
	"takes",
	"[reconstruction][launch_table]"
)
{
	// One volume of 2 x 3 x 4.
	const auto count = cuda::check_launch_table(
		em::correct_gridding_3d_operation(
			em::gridding_window::linear(),
			8
		),
		cuda::correct_gridding_3d_launchers::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>{ pivot };
		},
		{ 2, 3, 4 }
	);

	// float32 and float64.
	CHECK( count == 2 );
}
