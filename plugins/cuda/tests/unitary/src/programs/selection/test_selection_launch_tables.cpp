// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/selection/clip_functor.hpp>
#include <rexlib/backends/portable/programs/selection/maximum_functor.hpp>
#include <rexlib/backends/portable/programs/selection/minimum_functor.hpp>
#include <rexlib/backends/portable/programs/selection/where_functor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/selection/clip_operation.hpp>
#include <rexlib/ops/selection/maximum_operation.hpp>
#include <rexlib/ops/selection/minimum_operation.hpp>
#include <rexlib/ops/selection/where_operation.hpp>

#include <vector>

using namespace rexlib;

TEST_CASE(
	"the launchers of clip should be those of the types it takes",
	"[selection][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::clip_operation,
		portable::clip_functor
	>();

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of maximum should be those of the types it takes",
	"[selection][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::maximum_operation,
		portable::maximum_functor
	>();

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of minimum should be those of the types it takes",
	"[selection][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::minimum_operation,
		portable::minimum_functor
	>();

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of where should be those of the types it takes",
	"[selection][launch_table]"
)
{
	// The condition is a boolean, whatever the type of what it chooses.
	const auto count = cuda::check_functor_launch_table<
		ops::where_operation,
		portable::where_functor
	>(
		[] (numerical_type type)
		{
			return std::vector<numerical_type>{
				numerical_type::boolean,
				type,
				type,
			};
		}
	);

	CHECK( count == 16 );
}
