// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstdint>

using namespace rexlib;

TEMPLATE_TEST_CASE(
	"portable::box_window should place a sample on its nearest voxel, with "
	"halves away from 0",
	"[portable][box_window]",
	float,
	double
)
{
	const portable::box_window window;
	const auto coordinate = static_cast<TestType>(
		GENERATE(0.0, 0.3, 0.5, 0.7, 1.5, 2.49, -0.3, -0.5, -0.7, -1.5, -7.2)
	);

	const auto first = window.get_first_voxel(coordinate);

	CHECK( first == static_cast<std::int32_t>(std::round(coordinate)) );
	CHECK( window.get_weight(first, 0, coordinate) == TestType(1) );
	CHECK( portable::box_window::get_tap_count() == 1 );
}
