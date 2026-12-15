// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/volume_texture.hpp>

#include "../../../hardware/test_driver.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>

using namespace rexlib;

TEST_CASE(
	"volume_texture should hold the guard planes and the voxels up to N / 2 "
	"in magnitude",
	"[volume_texture]"
)
{
	using shape = std::array<std::size_t, 3>;
	const auto guard = cuda::volume_texture::guard_planes;

	CHECK( guard == 7 );
	CHECK( cuda::volume_texture::get_shape(1) == shape{{ guard + 1, 1, 1 }} );
	CHECK( cuda::volume_texture::get_shape(4) == shape{{ guard + 3, 5, 5 }} );
	CHECK( cuda::volume_texture::get_shape(5) == shape{{ guard + 3, 5, 5 }} );
}

TEST_CASE(
	"volume_texture should give complex_float32 a linear texture and "
	"complex_float64 none",
	"[volume_texture]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const cuda::volume_texture single(0, 8, numerical_type::complex_float32);
	const cuda::volume_texture twice(0, 8, numerical_type::complex_float64);

	CHECK( single.get_array() != nullptr );
	CHECK( single.get_surface() != 0 );
	CHECK( single.get_point_texture() != 0 );
	CHECK( single.get_linear_texture() != 0 );
	CHECK( twice.get_point_texture() != 0 );
	CHECK( twice.get_linear_texture() == 0 );
}

TEST_CASE(
	"volume_texture should hand its array over when moved",
	"[volume_texture]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	cuda::volume_texture first(0, 4, numerical_type::complex_float32);
	const auto array = first.get_array();
	const auto point = first.get_point_texture();

	cuda::volume_texture second(std::move(first));
	CHECK( second.get_array() == array );
	CHECK( second.get_point_texture() == point );
	CHECK( first.get_array() == nullptr );

	cuda::volume_texture third(0, 2, numerical_type::complex_float64);
	third = std::move(second);
	CHECK( third.get_array() == array );
	CHECK( second.get_array() == nullptr );
}

TEST_CASE(
	"volume_texture should refuse a type that is not complex",
	"[volume_texture]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	CHECK_THROWS_AS(
		cuda::volume_texture(0, 4, numerical_type::float32),
		std::invalid_argument
	);
}
