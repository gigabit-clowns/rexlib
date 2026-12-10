// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/complex/angle_functor.hpp>
#include <rexlib/backends/portable/programs/complex/conjugate_functor.hpp>
#include <rexlib/ops/complex/angle_operation.hpp>
#include <rexlib/ops/complex/conjugate_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of angle should be those of the types it takes",
	"[complex][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::angle_operation,
		portable::angle_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of conjugate should be those of the types it takes",
	"[complex][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::conjugate_operation,
		portable::conjugate_functor
	>();

	CHECK( count == 14 );
}
