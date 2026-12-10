// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/rounding/ceil_functor.hpp>
#include <rexlib/backends/portable/programs/rounding/floor_functor.hpp>
#include <rexlib/backends/portable/programs/rounding/round_functor.hpp>
#include <rexlib/backends/portable/programs/rounding/trunc_functor.hpp>
#include <rexlib/ops/rounding/ceil_operation.hpp>
#include <rexlib/ops/rounding/floor_operation.hpp>
#include <rexlib/ops/rounding/round_operation.hpp>
#include <rexlib/ops/rounding/trunc_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of ceil should be those of the types it takes",
	"[rounding][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::ceil_operation,
		portable::ceil_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of floor should be those of the types it takes",
	"[rounding][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::floor_operation,
		portable::floor_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of round should be those of the types it takes",
	"[rounding][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::round_operation,
		portable::round_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of trunc should be those of the types it takes",
	"[rounding][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::trunc_operation,
		portable::trunc_functor
	>();

	CHECK( count == 3 );
}
