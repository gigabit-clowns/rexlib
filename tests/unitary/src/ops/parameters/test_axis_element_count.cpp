// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/ops/parameters/axis_element_count.hpp>

using namespace rexlib;
using namespace rexlib::ops;

TEST_CASE(
	"axis_element_count should store its axes and the number of elements "
	"kept",
	"[axis_element_count]"
)
{
	const axis_element_count parameters(axis_list{ 2 }, 5);
	const auto axes = parameters.get_axes();
	CHECK( axis_list(axes.begin(), axes.end()) == axis_list{ 2 } );
	CHECK( parameters.get_count() == 5 );
}
