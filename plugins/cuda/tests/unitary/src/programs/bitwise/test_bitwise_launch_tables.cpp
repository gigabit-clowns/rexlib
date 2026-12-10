// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/bitwise/bitwise_and_functor.hpp>
#include <rexlib/backends/portable/programs/bitwise/bitwise_not_functor.hpp>
#include <rexlib/backends/portable/programs/bitwise/bitwise_or_functor.hpp>
#include <rexlib/backends/portable/programs/bitwise/bitwise_xor_functor.hpp>
#include <rexlib/backends/portable/programs/bitwise/left_shift_functor.hpp>
#include <rexlib/backends/portable/programs/bitwise/right_shift_functor.hpp>
#include <rexlib/ops/bitwise/bitwise_and_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_not_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_or_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_xor_operation.hpp>
#include <rexlib/ops/bitwise/left_shift_operation.hpp>
#include <rexlib/ops/bitwise/right_shift_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of bitwise_and should be those of the types it takes",
	"[bitwise][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::bitwise_and_operation,
		portable::bitwise_and_functor
	>();

	CHECK( count == 10 );
}

TEST_CASE(
	"the launchers of bitwise_not should be those of the types it takes",
	"[bitwise][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::bitwise_not_operation,
		portable::bitwise_not_functor
	>();

	CHECK( count == 10 );
}

TEST_CASE(
	"the launchers of bitwise_or should be those of the types it takes",
	"[bitwise][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::bitwise_or_operation,
		portable::bitwise_or_functor
	>();

	CHECK( count == 10 );
}

TEST_CASE(
	"the launchers of bitwise_xor should be those of the types it takes",
	"[bitwise][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::bitwise_xor_operation,
		portable::bitwise_xor_functor
	>();

	CHECK( count == 10 );
}

TEST_CASE(
	"the launchers of left_shift should be those of the types it takes",
	"[bitwise][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::left_shift_operation,
		portable::left_shift_functor
	>();

	CHECK( count == 8 );
}

TEST_CASE(
	"the launchers of right_shift should be those of the types it takes",
	"[bitwise][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::right_shift_operation,
		portable::right_shift_functor
	>();

	CHECK( count == 8 );
}
