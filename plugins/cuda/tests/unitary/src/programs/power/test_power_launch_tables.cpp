// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/power/abs2_functor.hpp>
#include <rexlib/backends/portable/programs/power/cbrt_functor.hpp>
#include <rexlib/backends/portable/programs/power/exp2_functor.hpp>
#include <rexlib/backends/portable/programs/power/exp_functor.hpp>
#include <rexlib/backends/portable/programs/power/expm1_functor.hpp>
#include <rexlib/backends/portable/programs/power/log10_functor.hpp>
#include <rexlib/backends/portable/programs/power/log1p_functor.hpp>
#include <rexlib/backends/portable/programs/power/log2_functor.hpp>
#include <rexlib/backends/portable/programs/power/log_functor.hpp>
#include <rexlib/backends/portable/programs/power/power_functor.hpp>
#include <rexlib/backends/portable/programs/power/reciprocal_functor.hpp>
#include <rexlib/backends/portable/programs/power/sqrt_functor.hpp>
#include <rexlib/backends/portable/programs/power/square_functor.hpp>
#include <rexlib/ops/power/abs2_operation.hpp>
#include <rexlib/ops/power/cbrt_operation.hpp>
#include <rexlib/ops/power/exp2_operation.hpp>
#include <rexlib/ops/power/exp_operation.hpp>
#include <rexlib/ops/power/expm1_operation.hpp>
#include <rexlib/ops/power/log10_operation.hpp>
#include <rexlib/ops/power/log1p_operation.hpp>
#include <rexlib/ops/power/log2_operation.hpp>
#include <rexlib/ops/power/log_operation.hpp>
#include <rexlib/ops/power/power_operation.hpp>
#include <rexlib/ops/power/reciprocal_operation.hpp>
#include <rexlib/ops/power/sqrt_operation.hpp>
#include <rexlib/ops/power/square_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of abs2 should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::abs2_operation,
		portable::abs2_functor
	>();

	CHECK( count == 14 );
}

TEST_CASE(
	"the launchers of cbrt should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::cbrt_operation,
		portable::cbrt_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of exp should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::exp_operation,
		portable::exp_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of exp2 should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::exp2_operation,
		portable::exp2_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of expm1 should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::expm1_operation,
		portable::expm1_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of log should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::log_operation,
		portable::log_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of log10 should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::log10_operation,
		portable::log10_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of log1p should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::log1p_operation,
		portable::log1p_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of log2 should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::log2_operation,
		portable::log2_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of power should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::power_operation,
		portable::power_functor
	>();

	CHECK( count == 14 );
}

TEST_CASE(
	"the launchers of reciprocal should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::reciprocal_operation,
		portable::reciprocal_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of sqrt should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::sqrt_operation,
		portable::sqrt_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of square should be those of the types it takes",
	"[power][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::square_operation,
		portable::square_functor
	>();

	CHECK( count == 14 );
}
