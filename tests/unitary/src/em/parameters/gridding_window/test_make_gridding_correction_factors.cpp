// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <em/parameters/gridding_window/gridding_window_transform.hpp>

#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/parameters/gridding_window/make_gridding_correction_factors.hpp> // editorconfig-checker-disable-line

#include <cstddef>

using namespace rexlib;

TEST_CASE(
	"make_gridding_correction_factors should invert the transform at the "
	"frequency of each index",
	"[make_gridding_correction_factors]"
)
{
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0)
	);
	const std::size_t grid_extent = GENERATE(1, 7, 16, 64);
	const std::size_t extent = GENERATE(0, 1, 2, 5, 16);
	const em::gridding_window_transform transform(window);

	const auto factors =
		em::make_gridding_correction_factors(window, grid_extent, extent);

	REQUIRE( factors.size() == extent );
	const auto origin = static_cast<double>(extent / 2);
	for (std::size_t i = 0; i < extent; ++i)
	{
		const auto frequency = (static_cast<double>(i) - origin) /
			static_cast<double>(grid_extent);
		CHECK( factors[i] == 1.0 / transform.evaluate(frequency) );
	}
}

TEST_CASE(
	"make_gridding_correction_factors should give 1 at the origin of the axis",
	"[make_gridding_correction_factors]"
)
{
	const std::size_t extent = GENERATE(1, 2, 7, 8);

	const auto factors = em::make_gridding_correction_factors(
		em::gridding_window::kaiser_bessel(1.5, 6.0),
		32,
		extent
	);

	CHECK( factors[extent / 2] == 1.0 );
}
