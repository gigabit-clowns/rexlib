// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/launch_geometry.hpp>
#include <hardware/device_profile.hpp>

#include <config.hpp>

#include <cstdint>

using namespace rexlib;

TEST_CASE(
	"make_launch_geometry should launch nothing for no elements",
	"[launch_geometry]"
)
{
	const cuda::device_profile profile(4, 65535);

	const auto geometry = cuda::make_launch_geometry(0, profile);

	CHECK( geometry.grid_size == 0 );
	CHECK( geometry.block_size == REXLIB_CUDA_BLOCK_SIZE );
}

TEST_CASE(
	"make_launch_geometry should give each element a thread while the device "
	"is not full",
	"[launch_geometry]"
)
{
	const cuda::device_profile profile(4, 65535);
	const std::uint64_t block = REXLIB_CUDA_BLOCK_SIZE;

	CHECK( cuda::make_launch_geometry(1, profile).grid_size == 1 );
	CHECK( cuda::make_launch_geometry(block, profile).grid_size == 1 );
	CHECK( cuda::make_launch_geometry(block + 1, profile).grid_size == 2 );
}

TEST_CASE(
	"make_launch_geometry should fill the device once at most",
	"[launch_geometry]"
)
{
	const cuda::device_profile profile(4, 65535);

	const auto geometry =
		cuda::make_launch_geometry(std::uint64_t(1) << 40, profile);

	CHECK( geometry.grid_size == 4 * REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR );
}

TEST_CASE(
	"make_launch_geometry should not exceed the grid the device takes",
	"[launch_geometry]"
)
{
	const cuda::device_profile profile(4, 3);

	const auto geometry =
		cuda::make_launch_geometry(std::uint64_t(1) << 40, profile);

	CHECK( geometry.grid_size == 3 );
}
