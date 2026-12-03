// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/slice_insertion/slice_entry.hpp>
#include <backends/cpu/em/skeletons/slice_insertion/volume_tiling.hpp>

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The order in which the tasks of a slice insertion are claimed:
 * the heaviest first.
 *
 * A task inserts the slices of one accumulator into one tile; the task t
 * is the tile t % tiles of the accumulator t / tiles. The work of a task is
 * estimated from up to eight of the slices of its accumulator: the
 * frequencies of a grid of about 32 by 32 over each slice, counted in the
 * tile of the voxel nearest to where they land, when that voxel is stored.
 * Tasks of equal estimates keep the order of their indices.
 */
class tile_claim_order
{
public:
	/**
	 * @brief Order the tasks of an insertion.
	 *
	 * @param entries The slices, those of each accumulator in a run of
	 * their own, the accumulators in order.
	 * @param accumulator_count The number of accumulators. Positive, and a
	 * divisor of the number of slices.
	 * @param tiling The tiles of each accumulator.
	 * @param volume_extent The extent N of the volume.
	 */
	tile_claim_order(
		span<const slice_entry> entries,
		std::size_t accumulator_count,
		const volume_tiling &tiling,
		std::size_t volume_extent
	);

	/**
	 * @brief Get the number of tasks.
	 *
	 * @return std::size_t The accumulators times the tiles.
	 */
	std::size_t get_task_count() const noexcept;

	/**
	 * @brief Get the task claimed at a position.
	 *
	 * @param position The position of the claim. Below get_task_count().
	 * @return std::size_t The index of the task.
	 */
	std::size_t get_task(std::size_t position) const noexcept;

private:
	std::vector<std::size_t> m_tasks;
};

} // namespace cpu
} // namespace rexlib
