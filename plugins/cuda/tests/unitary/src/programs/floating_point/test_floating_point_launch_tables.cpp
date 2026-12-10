// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/floating_point/copysign_functor.hpp>
#include <rexlib/backends/portable/programs/floating_point/sign_bit_functor.hpp>
#include <rexlib/ops/floating_point/copysign_operation.hpp>
#include <rexlib/ops/floating_point/sign_bit_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of copysign should be those of the types it takes",
	"[floating_point][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::copysign_operation,
		portable::copysign_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of sign_bit should be those of the types it takes",
	"[floating_point][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::sign_bit_operation,
		portable::sign_bit_functor
	>();

	CHECK( count == 3 );
}
