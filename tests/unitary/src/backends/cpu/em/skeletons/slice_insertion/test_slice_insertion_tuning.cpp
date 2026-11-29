// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/slice_insertion/slice_insertion_tuning.hpp>

#include <backends/cpu/config.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"slice_insertion_tuning should default to the values the configuration "
	"states",
	"[slice_insertion_tuning]"
)
{
	const slice_insertion_tuning tuning;

	CHECK(
		tuning.get_tile_byte_budget() ==
		REXLIB_SLICE_INSERTION_TILE_BYTE_BUDGET
	);
	CHECK(
		tuning.get_tiles_per_thread() ==
		REXLIB_SLICE_INSERTION_TILES_PER_THREAD
	);
}

TEST_CASE(
	"slice_insertion_tuning should keep the values it was given",
	"[slice_insertion_tuning]"
)
{
	const slice_insertion_tuning tuning(4096, 2);

	CHECK( tuning.get_tile_byte_budget() == 4096 );
	CHECK( tuning.get_tiles_per_thread() == 2 );
}
