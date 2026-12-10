// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/compare/equal_functor.hpp>
#include <rexlib/backends/portable/programs/compare/greater_equal_functor.hpp>
#include <rexlib/backends/portable/programs/compare/greater_functor.hpp>
#include <rexlib/backends/portable/programs/compare/less_equal_functor.hpp>
#include <rexlib/backends/portable/programs/compare/less_functor.hpp>
#include <rexlib/backends/portable/programs/compare/not_equal_functor.hpp>
#include <rexlib/ops/compare/equal_operation.hpp>
#include <rexlib/ops/compare/greater_equal_operation.hpp>
#include <rexlib/ops/compare/greater_operation.hpp>
#include <rexlib/ops/compare/less_equal_operation.hpp>
#include <rexlib/ops/compare/less_operation.hpp>
#include <rexlib/ops/compare/not_equal_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of equal should be those of the types it takes",
	"[compare][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::equal_operation,
		portable::equal_functor
	>();

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of greater should be those of the types it takes",
	"[compare][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::greater_operation,
		portable::greater_functor
	>();

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of greater_equal should be those of the types it takes",
	"[compare][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::greater_equal_operation,
		portable::greater_equal_functor
	>();

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of less should be those of the types it takes",
	"[compare][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::less_operation,
		portable::less_functor
	>();

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of less_equal should be those of the types it takes",
	"[compare][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::less_equal_operation,
		portable::less_equal_functor
	>();

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of not_equal should be those of the types it takes",
	"[compare][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::not_equal_operation,
		portable::not_equal_functor
	>();

	CHECK( count == 16 );
}
