// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/slice_window_arguments.hpp>
#include <hardware/device_table.hpp>

#include "../../../hardware/test_driver.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

using namespace rexlib;

TEST_CASE(
	"get_window_tap_count should count the voxels a window weighs along "
	"an axis",
	"[slice_window_arguments]"
)
{
	using em::gridding_window;
	CHECK( cuda::get_window_tap_count(gridding_window::nearest()) == 1 );
	CHECK( cuda::get_window_tap_count(gridding_window::linear()) == 2 );
	CHECK(
		cuda::get_window_tap_count(gridding_window::kaiser_bessel(1.5, 6.0)) ==
		3
	);
	CHECK(
		cuda::get_window_tap_count(gridding_window::kaiser_bessel(1.9, 6.0)) ==
		4
	);
	CHECK(
		cuda::get_window_tap_count(gridding_window::kaiser_bessel(2.0, 9.0)) ==
		4
	);
}

TEST_CASE(
	"make_device_slice_window should give the box and the triangle no "
	"table",
	"[slice_window_arguments]"
)
{
	for (
		const auto &window :
		{ em::gridding_window::nearest(), em::gridding_window::linear() }
	)
	{
		const auto made = cuda::make_device_slice_window(
			window, numerical_type::float32, nullptr, 0
		);

		CHECK( made.table == nullptr );
		CHECK( made.arguments.window_table == nullptr );
		CHECK( made.arguments.step_count == 0 );
	}
}

TEST_CASE(
	"make_device_slice_window should put the table of a Kaiser-Bessel "
	"window on the device, in the type asked for",
	"[slice_window_arguments]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto window = em::gridding_window::kaiser_bessel(2.0, 9.0);
	const auto table = em::make_kaiser_bessel_table(2.0, 9.0);

	const auto single = cuda::make_device_slice_window(
		window, numerical_type::float32, nullptr, 0
	);
	const auto wide = cuda::make_device_slice_window(
		window, numerical_type::float64, nullptr, 0
	);

	REQUIRE( single.table != nullptr );
	REQUIRE( wide.table != nullptr );
	CHECK( single.arguments.window_table == single.table->get_data() );
	CHECK( wide.arguments.window_table == wide.table->get_data() );
	CHECK( 2 * single.table->get_size() == wide.table->get_size() );
	CHECK( wide.table->get_size() == table.get_values().size() * 8 );
	CHECK( single.arguments.step_count == table.get_step_count() );
	CHECK( single.arguments.scale == table.get_scale() );
	CHECK( single.arguments.half_width == 2.0 );
}
