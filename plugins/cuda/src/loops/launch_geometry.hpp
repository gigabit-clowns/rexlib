// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>

namespace rexlib
{
namespace cuda
{

class device_profile;

/**
 * @brief The grid and block of a launch that walks its elements with a
 * grid-stride loop.
 *
 * Plain, so that a `.cpp` computes it and a `.cu` launches with it.
 */
struct launch_geometry
{
	/// Blocks of the grid. Zero when there is nothing to launch.
	unsigned grid_size;

	/// Threads of each block.
	unsigned block_size;
};

/**
 * @brief Size the launch of a grid-stride loop over a number of elements.
 *
 * One thread per element, until the grid would hold more blocks than
 * @ref REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR for each multiprocessor or than
 * the device takes; past that each thread takes several elements.
 *
 * @param count Number of elements.
 * @param profile The profile of the device.
 * @return launch_geometry The geometry. Its grid is empty when @p count is
 * zero.
 */
launch_geometry make_launch_geometry(
	std::uint64_t count,
	const device_profile &profile
) noexcept;

} // namespace cuda
} // namespace rexlib
