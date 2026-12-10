// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <loops/element_index_tags.hpp>
#include <skeletons/elementwise/functor_elementwise_launchers.hpp>

#include <rexlib/backends/portable/programs/random/fold_in_key_functor.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/random/fold_in_key_operation.hpp>
#include <rexlib/ops/random/split_key_operation.hpp>

#include <vector>

using namespace rexlib;

TEST_CASE(
	"the launchers of fold_in_key should be those of the types it takes",
	"[random][launch_table]"
)
{
	const auto count = cuda::check_functor_launch_table<
		ops::fold_in_key_operation,
		portable::fold_in_key_functor
	>();

	CHECK( count == 1 );
}

TEST_CASE(
	"the launchers of split_key should be those of the types it takes",
	"[random][launch_table]"
)
{
	const auto count = cuda::check_launch_table(
		ops::split_key_operation(3),
		cuda::functor_elementwise_launchers<
			ops::split_key_operation,
			portable::fold_in_key_functor,
			cuda::core_index_tag
		>::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>{ pivot };
		}
	);

	CHECK( count == 1 );
}
