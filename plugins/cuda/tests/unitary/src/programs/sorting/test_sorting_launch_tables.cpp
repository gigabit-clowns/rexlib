// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <skeletons/top_selection/order_top_selection_launchers.hpp>
#include <skeletons/top_selection/top_selection_launcher.hpp>

#include <rexlib/backends/portable/programs/sorting/larger_first.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/ops/parameters/axis_element_count.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/sorting/top_k_operation.hpp>

#include <vector>

using namespace rexlib;

namespace rexlib
{
namespace cuda
{

/**
 * @brief Tell whether an entry of a selection launch table holds launchers,
 * and check that it holds all three or none.
 *
 * @param launcher The entry.
 * @return true If there are launchers.
 */
inline bool has_launcher(const top_selection_launcher &launcher)
{
	const bool has_select = launcher.select != nullptr;
	CHECK( (launcher.sort != nullptr) == has_select );
	CHECK( (launcher.size_sort_storage != nullptr) == has_select );
	return has_select;
}

} // namespace cuda
} // namespace rexlib

TEST_CASE(
	"the launchers of top_k should be those of the types it takes",
	"[sorting][launch_table]"
)
{
	const auto count = cuda::check_launch_table(
		ops::top_k_operation(
			ops::axis_element_count(ops::axis_list{ 0 }, 2)
		),
		cuda::order_top_selection_launchers<
			ops::top_k_operation,
			portable::larger_first
		>::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>(1, pivot);
		},
		{ 4 }
	);

	CHECK( count == 13 );
}
