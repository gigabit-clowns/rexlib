// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/reduction/test_reducer_launch_table.hpp"
#include "../../skeletons/scan/test_scan_launch_table.hpp"

#include <loops/element_index_tags.hpp>

#include <rexlib/backends/portable/programs/reduction/all_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/amax_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/amin_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/any_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/argmax_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/argmin_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/count_nonzero_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/mean_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/product_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/ops/reduction/all_operation.hpp>
#include <rexlib/ops/reduction/amax_operation.hpp>
#include <rexlib/ops/reduction/amin_operation.hpp>
#include <rexlib/ops/reduction/any_operation.hpp>
#include <rexlib/ops/reduction/argmax_operation.hpp>
#include <rexlib/ops/reduction/argmin_operation.hpp>
#include <rexlib/ops/reduction/count_nonzero_operation.hpp>
#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>
#include <rexlib/ops/reduction/logsumexp_operation.hpp>
#include <rexlib/ops/reduction/mean_operation.hpp>
#include <rexlib/ops/reduction/product_operation.hpp>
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

TEST_CASE(
	"the launchers of product should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<portable::product_reducer>(
		ops::product_operation(ops::axis_list{}, false)
	);

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of amin should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<portable::amin_reducer>(
		ops::amin_operation(ops::axis_list{}, false)
	);

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of amax should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<portable::amax_reducer>(
		ops::amax_operation(ops::axis_list{}, false)
	);

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of argmin should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	// The types amin takes, every one but the complex ones.
	const auto count = cuda::check_reducer_launch_table<
		portable::argmin_reducer,
		cuda::linear_index_tag
	>(ops::argmin_operation(ops::axis_list{}, false));

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of argmax should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	// The types amin takes, every one but the complex ones.
	const auto count = cuda::check_reducer_launch_table<
		portable::argmax_reducer,
		cuda::linear_index_tag
	>(ops::argmax_operation(ops::axis_list{}, false));

	CHECK( count == 13 );
}

TEST_CASE(
	"the launchers of any should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<portable::any_reducer>(
		ops::any_operation(ops::axis_list{}, false)
	);

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of all should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<portable::all_reducer>(
		ops::all_operation(ops::axis_list{}, false)
	);

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of count_nonzero should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<
		portable::count_nonzero_reducer
	>(ops::count_nonzero_operation(ops::axis_list{}, false));

	CHECK( count == 16 );
}

TEST_CASE(
	"the launchers of logsumexp should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	// float16, float32 and float64.
	const auto count = cuda::check_reducer_launch_table<
		portable::logsumexp_reducer
	>(ops::logsumexp_operation(ops::axis_list{}, false));

	CHECK( count == 3 );
}

TEST_CASE(
	"the launchers of mean should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count = cuda::check_reducer_launch_table<portable::mean_reducer>(
		ops::mean_operation(ops::axis_list{}, false)
	);

	CHECK( count == 14 );
}

TEST_CASE(
	"the launchers of cumulative_sum should be those of the types it takes",
	"[reduction][launch_table]"
)
{
	const auto count =
		cuda::check_reducer_scan_launch_table<portable::sum_reducer>(
			ops::cumulative_sum_operation(ops::axis_list{ 0 }),
			{ 4 }
		);

	CHECK( count == 16 );
}
