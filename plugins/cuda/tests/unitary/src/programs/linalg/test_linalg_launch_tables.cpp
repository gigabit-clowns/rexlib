// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/reduction/test_reducer_launch_table.hpp"

#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>
#include <rexlib/ops/linalg/vecdot_operation.hpp>

using namespace rexlib;

TEST_CASE(
	"the launchers of vecdot should be those of the types it takes",
	"[linalg][launch_table]"
)
{
	// Vectors of three elements contracted along their only axis.
	const auto count = cuda::check_reducer_launch_table<
		portable::vecdot_reducer
	>(ops::vecdot_operation(ops::axis_list{ 0 }, false), { 3 });

	// The four signed and four unsigned integers, three floating point and
	// three complex types: no boolean, no character.
	CHECK( count == 14 );
}
