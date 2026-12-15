// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/programs/reconstruction/gridding_correction_factors_key.hpp>

#include <rexlib/em/ops/parameters/gridding_window.hpp>

using namespace rexlib;

namespace
{

cuda::gridding_correction_factors_key make_key(
	int ordinal,
	const em::gridding_window &window,
	std::size_t grid_extent,
	std::size_t extent
)
{
	return cuda::gridding_correction_factors_key(
		ordinal,
		window,
		grid_extent,
		extent
	);
}

} // anonymous namespace

TEST_CASE(
	"a gridding_correction_factors_key should name the device, the window, "
	"the grid and the axis",
	"[gridding_correction_factors_key]"
)
{
	const auto window = em::gridding_window::kaiser_bessel(2.0, 9.0);
	const auto key = make_key(0, window, 64, 32);

	CHECK( key.equals(make_key(0, window, 64, 32)) );
	CHECK( key.hash() == make_key(0, window, 64, 32).hash() );
	CHECK( !key.equals(make_key(1, window, 64, 32)) );
	CHECK( !key.equals(make_key(0, window, 65, 32)) );
	CHECK( !key.equals(make_key(0, window, 64, 33)) );
	CHECK( !key.equals(
		make_key(0, em::gridding_window::kaiser_bessel(2.0, 9.5), 64, 32)
	) );
	CHECK( !key.equals(
		make_key(0, em::gridding_window::kaiser_bessel(2.5, 9.0), 64, 32)
	) );
	CHECK( !make_key(0, em::gridding_window::nearest(), 64, 32).equals(
		make_key(0, em::gridding_window::linear(), 64, 32)
	) );
}

TEST_CASE(
	"a gridding_correction_factors_key should hash a shape of -0 as one "
	"of 0",
	"[gridding_correction_factors_key]"
)
{
	const auto positive = make_key(
		0,
		em::gridding_window::kaiser_bessel(1.5, 0.0),
		16,
		16
	);
	const auto negative = make_key(
		0,
		em::gridding_window::kaiser_bessel(1.5, -0.0),
		16,
		16
	);

	CHECK( positive.equals(negative) );
	CHECK( positive.hash() == negative.hash() );
}
