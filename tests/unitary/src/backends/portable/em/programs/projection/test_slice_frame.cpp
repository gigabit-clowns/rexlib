// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp> // editorconfig-checker-disable-line

#include <array>
#include <cstddef>

using namespace rexlib::portable;

TEST_CASE(
	"slice_frame should scale the rows of the transform into frequency steps",
	"[portable_slice_frame]"
)
{
	const std::array<double, 3> x_row = {{ 1, 0, -0.25 }};
	const std::array<double, 3> y_row = {{ 0, 0.5, 0.5 }};

	const slice_frame frame(x_row, y_row, 2.0);

	CHECK( frame.get_x_step() == std::array<double, 3>{{ 2.0, 0.0, -0.5 }} );
	CHECK( frame.get_y_step() == std::array<double, 3>{{ 0.0, 1.0, 1.0 }} );
}

TEST_CASE(
	"slice_frame should round each step once, as the product in double",
	"[portable_slice_frame]"
)
{
	const std::array<double, 3> x_row = {{ 0.1, 0.2, 0.3 }};
	const std::array<double, 3> y_row = {{ 0.7, 0.11, 0.13 }};
	const auto scale = 64.0 / 33.0;

	const slice_frame frame(x_row, y_row, scale);

	for (std::size_t axis = 0; axis < 3; ++axis)
	{
		CHECK( frame.get_x_step()[axis] == x_row[axis] * scale );
		CHECK( frame.get_y_step()[axis] == y_row[axis] * scale );
	}
}
