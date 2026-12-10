// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <rexlib/backends/portable/programs/arithmetic/add_functor.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of add should be those of the types it takes",
	"[arithmetic][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::add_operation,
		portable::add_functor
	>();

	CHECK( count == 16 );
}
