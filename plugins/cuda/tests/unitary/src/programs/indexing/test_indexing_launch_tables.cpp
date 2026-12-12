// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <programs/indexing/take_along_axis_launchers.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/indexing/take_along_axis_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <vector>

using namespace rexlib;

TEST_CASE(
	"the launchers of take_along_axis should be those of every type",
	"[indexing][launch_table]"
)
{
	const auto count = cuda::check_launch_table(
		ops::take_along_axis_operation(
			ops::axis_selection(ops::axis_list{ 0 })
		),
		cuda::take_along_axis_launchers::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>{ pivot, numerical_type::int64 };
		},
		{ 4 }
	);

	CHECK( count == static_cast<std::size_t>(numerical_type::count) );
}
