// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/core_map_schedule.hpp>
#include <loops/core_walk.hpp>
#include <hardware/device_profile.hpp>

#include <config.hpp>

#include <cstdint>

using namespace rexlib;

namespace
{

/// The walk of a core of one axis.
cuda::core_walk make_line(std::uint32_t extent)
{
	cuda::core_walk walk;
	if (extent != 1)
	{
		walk.add_step(0, extent);
	}
	return walk;
}

} // anonymous namespace

TEST_CASE(
	"make_core_map_schedule should take whole cores in a block when they "
	"are small",
	"[core_map_schedule]"
)
{
	const std::uint32_t item = REXLIB_CUDA_CORE_MAP_ITEM_SIZE;

	SECTION( "a core of one position" )
	{
		const auto schedule = cuda::make_core_map_schedule(make_line(1), 0, 4);

		CHECK( schedule.regime == cuda::core_map_regime::tiles );
		CHECK( schedule.span.get_divisor() == 1 );
		CHECK( schedule.rows == REXLIB_CUDA_BLOCK_SIZE );
	}
	SECTION( "17 positions" )
	{
		const auto schedule =
			cuda::make_core_map_schedule(make_line(17), 4, 68);

		CHECK( schedule.regime == cuda::core_map_regime::tiles );
		CHECK( schedule.span.get_divisor() == 17 );
		CHECK( schedule.rows == (item + 16) / 17 );
	}
	SECTION( "129 positions" )
	{
		const auto schedule =
			cuda::make_core_map_schedule(make_line(129), 4, 516);

		CHECK( schedule.span.get_divisor() == 129 );
		CHECK( schedule.rows == (item + 128) / 129 );
	}
}

TEST_CASE(
	"make_core_map_schedule should cut a large core into spans of one batch "
	"element",
	"[core_map_schedule]"
)
{
	for (const std::uint32_t count : {
		std::uint32_t(REXLIB_CUDA_CORE_MAP_ITEM_SIZE),
		std::uint32_t(33024),
		std::uint32_t(1) << 24
	})
	{
		INFO( count );
		const auto schedule =
			cuda::make_core_map_schedule(make_line(count), 4, 4 * count);

		CHECK( schedule.regime == cuda::core_map_regime::tiles );
		CHECK( schedule.rows == 1 );
		CHECK( schedule.span.get_divisor() == REXLIB_CUDA_CORE_MAP_ITEM_SIZE );
	}
}

TEST_CASE(
	"make_core_map_schedule should give a thread to each batch element when "
	"the batch lies closer in memory than the core",
	"[core_map_schedule]"
)
{
	SECTION( "batch closer" )
	{
		const auto schedule =
			cuda::make_core_map_schedule(make_line(33024), 4000, 4);

		CHECK( schedule.regime == cuda::core_map_regime::batch_inner );
		CHECK( schedule.rows == 1 );
		CHECK( schedule.span.get_divisor() == REXLIB_CUDA_CORE_MAP_CHUNK );
	}
	SECTION( "a core shorter than a chunk" )
	{
		const auto schedule = cuda::make_core_map_schedule(make_line(3), 40, 4);

		CHECK( schedule.regime == cuda::core_map_regime::batch_inner );
		CHECK( schedule.span.get_divisor() == 3 );
	}
	SECTION( "no batch axis" )
	{
		const auto schedule =
			cuda::make_core_map_schedule(make_line(33024), 4000, 0);

		CHECK( schedule.regime == cuda::core_map_regime::tiles );
	}
	SECTION( "a core of one position" )
	{
		const auto schedule = cuda::make_core_map_schedule(make_line(1), 0, 4);

		CHECK( schedule.regime == cuda::core_map_regime::tiles );
	}
	SECTION( "equal strides" )
	{
		const auto schedule = cuda::make_core_map_schedule(make_line(5), 4, 4);

		CHECK( schedule.regime == cuda::core_map_regime::tiles );
	}
}

TEST_CASE(
	"a core_map_schedule should count its work items",
	"[core_map_schedule]"
)
{
	const cuda::core_map_schedule schedule{
		cuda::core_map_regime::tiles,
		3,
		cuda::fast_divisor(10)
	};

	CHECK( schedule.get_item_count(0, 25) == 0 );
	CHECK( schedule.get_item_count(7, 0) == 0 );
	CHECK( schedule.get_item_count(7, 25) == 3 * 3 );
	CHECK( schedule.get_item_count(6, 30) == 2 * 3 );
	CHECK(
		schedule.get_item_count(1, ~std::uint32_t(0)) ==
			(std::uint64_t(~std::uint32_t(0)) + 9) / 10
	);
}

TEST_CASE(
	"make_core_map_geometry should give a block to each work item, filling "
	"the device once at most",
	"[core_map_schedule]"
)
{
	const cuda::device_profile profile(4, 65535);
	const cuda::core_map_schedule schedule{
		cuda::core_map_regime::tiles,
		1,
		cuda::fast_divisor(REXLIB_CUDA_CORE_MAP_ITEM_SIZE)
	};
	const std::uint32_t item = REXLIB_CUDA_CORE_MAP_ITEM_SIZE;

	CHECK( cuda::make_core_map_geometry(schedule, 0, item, profile)
		.grid_size == 0 );
	CHECK( cuda::make_core_map_geometry(schedule, 3, item, profile)
		.grid_size == 3 );
	CHECK( cuda::make_core_map_geometry(schedule, 3, 2 * item + 1, profile)
		.grid_size == 9 );
	const auto full =
		cuda::make_core_map_geometry(schedule, 1000, item, profile);
	CHECK( full.grid_size == 4 * REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR );
	CHECK( full.block_size == REXLIB_CUDA_BLOCK_SIZE );
	CHECK( cuda::make_core_map_geometry(
		schedule,
		1000,
		item,
		cuda::device_profile(4, 3)
	).grid_size == 3 );
}

TEST_CASE(
	"make_core_map_geometry should give a thread to each batch element and "
	"chunk when the batch lies closer",
	"[core_map_schedule]"
)
{
	const cuda::device_profile profile(4, 65535);
	const cuda::core_map_schedule schedule{
		cuda::core_map_regime::batch_inner,
		1,
		cuda::fast_divisor(10)
	};

	const auto geometry = cuda::make_core_map_geometry(
		schedule,
		2 * REXLIB_CUDA_BLOCK_SIZE,
		25,
		profile
	);

	CHECK( geometry.grid_size == 2 * 3 );
	CHECK( geometry.block_size == REXLIB_CUDA_BLOCK_SIZE );
}
