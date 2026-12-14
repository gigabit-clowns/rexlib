// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstdint>

using namespace rexlib;

TEMPLATE_TEST_CASE(
	"portable::triangle_window should place a sample on the voxels around "
	"it, with linear weights",
	"[portable][triangle_window]",
	float,
	double
)
{
	const portable::triangle_window window;
	const auto coordinate = static_cast<TestType>(
		GENERATE(0.0, 0.25, 0.5, 1.0, 3.75, -0.25, -1.0, -1.5, -6.125)
	);

	const auto first = window.get_first_voxel(coordinate);
	const auto fraction = coordinate - static_cast<TestType>(first);

	CHECK( first == static_cast<std::int32_t>(std::floor(coordinate)) );
	CHECK( window.get_weight(first, 0, coordinate) == TestType(1) - fraction );
	CHECK( window.get_weight(first, 1, coordinate) == fraction );
	CHECK( portable::triangle_window::get_tap_count() == 2 );
}
