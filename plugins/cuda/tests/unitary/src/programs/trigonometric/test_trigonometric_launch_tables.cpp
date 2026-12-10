// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/trigonometric/atan2_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/cos_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/cosh_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/degrees_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/hypot_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/radians_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/sin_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/sincos_functor.hpp>
#include <rexlib/backends/portable/programs/trigonometric/sinh_functor.hpp>
#include <rexlib/ops/trigonometric/atan2_operation.hpp>
#include <rexlib/ops/trigonometric/cos_operation.hpp>
#include <rexlib/ops/trigonometric/cosh_operation.hpp>
#include <rexlib/ops/trigonometric/degrees_operation.hpp>
#include <rexlib/ops/trigonometric/hypot_operation.hpp>
#include <rexlib/ops/trigonometric/radians_operation.hpp>
#include <rexlib/ops/trigonometric/sin_operation.hpp>
#include <rexlib/ops/trigonometric/sincos_operation.hpp>
#include <rexlib/ops/trigonometric/sinh_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of atan2 should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::atan2_operation,
		portable::atan2_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of cos should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::cos_operation,
		portable::cos_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of cosh should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::cosh_operation,
		portable::cosh_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of degrees should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::degrees_operation,
		portable::degrees_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of hypot should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::hypot_operation,
		portable::hypot_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of radians should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::radians_operation,
		portable::radians_functor
	>();

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of sin should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::sin_operation,
		portable::sin_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of sincos should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::sincos_operation,
		portable::sincos_functor
	>();

	CHECK( count == 6 );
}

TEST_CASE(
	"the launchers of sinh should be those of the types it takes",
	"[trigonometric][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::sinh_operation,
		portable::sinh_functor
	>();

	CHECK( count == 6 );
}
