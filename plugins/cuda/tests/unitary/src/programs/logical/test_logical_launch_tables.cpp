// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/logical/is_finite_functor.hpp>
#include <rexlib/backends/portable/programs/logical/is_inf_functor.hpp>
#include <rexlib/backends/portable/programs/logical/is_nan_functor.hpp>
#include <rexlib/backends/portable/programs/logical/logical_and_functor.hpp>
#include <rexlib/backends/portable/programs/logical/logical_not_functor.hpp>
#include <rexlib/backends/portable/programs/logical/logical_or_functor.hpp>
#include <rexlib/backends/portable/programs/logical/logical_xor_functor.hpp>
#include <rexlib/ops/logical/is_finite_operation.hpp>
#include <rexlib/ops/logical/is_inf_operation.hpp>
#include <rexlib/ops/logical/is_nan_operation.hpp>
#include <rexlib/ops/logical/logical_and_operation.hpp>
#include <rexlib/ops/logical/logical_not_operation.hpp>
#include <rexlib/ops/logical/logical_or_operation.hpp>
#include <rexlib/ops/logical/logical_xor_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of is_finite should be those of the types it takes",
	"[logical][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::is_finite_operation,
		portable::is_finite_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of is_inf should be those of the types it takes",
	"[logical][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::is_inf_operation,
		portable::is_inf_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of is_nan should be those of the types it takes",
	"[logical][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::is_nan_operation,
		portable::is_nan_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of logical_and should be those of the types it takes",
	"[logical][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::logical_and_operation,
		portable::logical_and_functor
	>();

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of logical_not should be those of the types it takes",
	"[logical][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::logical_not_operation,
		portable::logical_not_functor
	>();

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of logical_or should be those of the types it takes",
	"[logical][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::logical_or_operation,
		portable::logical_or_functor
	>();

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of logical_xor should be those of the types it takes",
	"[logical][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::logical_xor_operation,
		portable::logical_xor_functor
	>();

	CHECK( count == 16 );
}
