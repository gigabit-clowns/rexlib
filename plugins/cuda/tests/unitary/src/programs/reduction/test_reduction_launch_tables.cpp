// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/reduction/test_reducer_launch_table.hpp"

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of sum should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<portable::sum_reducer>(
		ops::sum_operation(ops::axis_list{}, false)
	);

	CHECK( count == 16 );
}
