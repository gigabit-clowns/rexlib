// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/tile_claim_order.hpp>

#include <rexlib/core/span.hpp>

#include <algorithm>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

const std::size_t extent = 32;

// A slice of 16 samples into the volume, its x and y along those of the
// volume: it lies on the plane z = 0.
slice_entry make_flat_slice(std::ptrdiff_t last_shell)
{
	return slice_entry(
		slice_frame({{ 1, 0, 0 }}, {{ 0, 1, 0 }}, 2.0),
		last_shell,
		1.0,
		0,
		0,
		0
	);
}

// A slice that lies on the plane y = 0.
slice_entry make_upright_slice()
{
	return slice_entry(
		slice_frame({{ 1, 0, 0 }}, {{ 0, 0, 1 }}, 2.0),
		8,
		1.0,
		0,
		0,
		0
	);
}

std::vector<std::size_t> list_tasks(const tile_claim_order &order)
{
	std::vector<std::size_t> tasks;
	for (std::size_t i = 0; i < order.get_task_count(); ++i)
	{
		tasks.push_back(order.get_task(i));
	}
	return tasks;
}

} // anonymous namespace

TEST_CASE(
	"tile_claim_order should claim every task once",
	"[tile_claim_order]"
)
{
	const volume_tiling tiling(extent, 8);
	const std::vector<slice_entry> entries = {
		make_flat_slice(8), make_upright_slice(),
		make_upright_slice(), make_flat_slice(8)
	};

	const tile_claim_order order(make_span(entries), 2, tiling, extent);

	REQUIRE( order.get_task_count() == 2 * tiling.get_tile_count() );
	auto tasks = list_tasks(order);
	std::sort(tasks.begin(), tasks.end());
	for (std::size_t i = 0; i < tasks.size(); ++i)
	{
		CHECK( tasks[i] == i );
	}
}

TEST_CASE(
	"tile_claim_order should claim first the tiles a slice crosses",
	"[tile_claim_order]"
)
{
	// The plane z = 0 crosses the tiles of the first row along z.
	const volume_tiling tiling(extent, 8);
	const std::vector<slice_entry> entries = { make_flat_slice(8) };

	const tile_claim_order order(make_span(entries), 1, tiling, extent);

	const auto tasks = list_tasks(order);
	REQUIRE( tasks.size() == 16 );
	for (std::size_t i = 0; i < 4; ++i)
	{
		CHECK( tasks[i] < 4 );
	}
	for (std::size_t i = 4; i < tasks.size(); ++i)
	{
		CHECK( tasks[i] >= 4 );
	}
}

TEST_CASE(
	"tile_claim_order should claim first the tiles that hold the most",
	"[tile_claim_order]"
)
{
	// The planes z = 0 and y = 0 cross along the x axis, in the first
	// tile, which both of them cross.
	const volume_tiling tiling(extent, 8);
	const std::vector<slice_entry> entries = {
		make_flat_slice(8), make_upright_slice()
	};

	const tile_claim_order order(make_span(entries), 1, tiling, extent);

	const auto tasks = list_tasks(order);
	REQUIRE( tasks.size() == 16 );
	CHECK( tasks[0] == 0 );
}

TEST_CASE(
	"tile_claim_order should keep the order of the tasks of equal estimates",
	"[tile_claim_order]"
)
{
	// A slice without a shell to insert adds nothing to any estimate.
	const volume_tiling tiling(extent, 8);
	const std::vector<slice_entry> entries = {
		make_flat_slice(-1), make_flat_slice(-1)
	};

	const tile_claim_order order(make_span(entries), 2, tiling, extent);

	const auto tasks = list_tasks(order);
	for (std::size_t i = 0; i < tasks.size(); ++i)
	{
		CHECK( tasks[i] == i );
	}
}

TEST_CASE(
	"tile_claim_order should estimate each accumulator from its own slices",
	"[tile_claim_order]"
)
{
	// Only the second accumulator has a slice to insert.
	const volume_tiling tiling(extent, 8);
	const std::vector<slice_entry> entries = {
		make_flat_slice(-1), make_flat_slice(8)
	};

	const tile_claim_order order(make_span(entries), 2, tiling, extent);

	const auto tasks = list_tasks(order);
	REQUIRE( tasks.size() == 32 );
	for (std::size_t i = 0; i < 4; ++i)
	{
		CHECK( tasks[i] >= 16 );
		CHECK( tasks[i] < 20 );
	}
}
