// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core_walk.hpp"
#include "fast_divisor.hpp"
#include "launch_geometry.hpp"

#include <rexlib/backends/portable/annotations.hpp>

#include <cstdint>

namespace rexlib
{
namespace cuda
{

class device_profile;

/**
 * @brief How the threads of a core map share out the positions of its
 * batch elements.
 */
enum class core_map_regime
{
	/// A block takes work items, each some batch elements and a span of
	/// their cores, builds the map of each batch element once, in shared
	/// memory, and computes the item's positions with all its threads, in
	/// the order of the walk. For a core that lies closer in memory than
	/// the batch.
	tiles,
	/// A thread takes a batch element and a chunk of its core, builds the
	/// map and computes the chunk's positions, adjacent threads taking
	/// adjacent batch elements. For a batch that lies closer in memory than
	/// the core.
	batch_inner
};

/**
 * @brief How a core map shares out its work, the same at every launch.
 *
 * Plain, so that a `.cpp` makes it and a `.cu` reads it.
 */
struct core_map_schedule
{
	/// How the threads share out the positions.
	core_map_regime regime;

	/// The batch elements of a work item; one for @ref
	/// core_map_regime::batch_inner. At most the threads of a block.
	std::uint32_t rows;

	/// The positions of a core a work item takes, or a thread of @ref
	/// core_map_regime::batch_inner. At least one.
	fast_divisor span;

	/**
	 * @brief Get the number of work items of a launch.
	 *
	 * @param batch_count The batch elements of the launch.
	 * @param core_count The positions of a core.
	 * @return std::uint64_t The items: groups of @ref rows batch elements
	 * by spans of their cores, or, for @ref core_map_regime::batch_inner,
	 * batch elements by chunks. Zero when either count is zero.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_item_count(
		std::uint64_t batch_count,
		std::uint32_t core_count
	) const noexcept
	{
		const auto size = span.get_divisor();
		const auto spans = (std::uint64_t(core_count) + size - 1) / size;
		return (batch_count + rows - 1) / rows * spans;
	}
};

/**
 * @brief Plan how a core map shares out its work.
 *
 * The regime is @ref core_map_regime::batch_inner when the output steps
 * between batch elements by fewer bytes than between the first two
 * positions of its walk, and @ref core_map_regime::tiles otherwise, a core
 * of one position included. A tile takes one batch element and a span of
 * @ref REXLIB_CUDA_CORE_MAP_ITEM_SIZE positions of its core when it holds
 * that many, and otherwise as many whole cores as reach that size, at most
 * @ref REXLIB_CUDA_BLOCK_SIZE.
 *
 * @param walk The walk of the core of the output.
 * @param core_stride How far apart the first two positions of the walk
 * are in the output, in bytes, as a magnitude. Ignored when the walk has
 * no step.
 * @param batch_stride How far apart in the output the batch elements
 * closest to each other are, in bytes, as a magnitude. Zero when the batch
 * has no axis.
 * @return core_map_schedule The schedule.
 */
core_map_schedule make_core_map_schedule(
	const core_walk &walk,
	std::int64_t core_stride,
	std::int64_t batch_stride
) noexcept;

/**
 * @brief Size the launch of a core map.
 *
 * @ref core_map_regime::tiles gives a block of
 * @ref REXLIB_CUDA_BLOCK_SIZE threads to each work item, up to
 * @ref REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR blocks for each
 * multiprocessor, each block then taking a contiguous range of items; @ref
 * core_map_regime::batch_inner gives a thread to each, as
 * @ref make_launch_geometry does.
 *
 * @param schedule The schedule.
 * @param batch_count The batch elements of a launch.
 * @param core_count The positions of a core.
 * @param profile The profile of the device.
 * @return launch_geometry The geometry. Its grid is empty when there is no
 * work item.
 */
launch_geometry make_core_map_geometry(
	const core_map_schedule &schedule,
	std::uint64_t batch_count,
	std::uint32_t core_count,
	const device_profile &profile
) noexcept;

} // namespace cuda
} // namespace rexlib
