// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>

namespace rexlib
{

class program_cache;

namespace cuda
{

class device_table;

/**
 * @brief What a kernel that reads a volume through a window takes of the
 * window: the Kaiser-Bessel table, unused by the box and the triangle.
 */
struct slice_window_arguments
{
	/// The table of the window in the element type of the transforms, on
	/// the device.
	const void *window_table;
	/// The steps of the table, as kaiser_bessel_table gives them.
	std::int32_t step_count;
	/// Steps per voxel.
	double scale;
	/// The half-width of the window, in voxels.
	double half_width;
};

/**
 * @brief The arguments of a window with the table they point to.
 */
struct device_slice_window
{
	/// The arguments.
	slice_window_arguments arguments;
	/// The table of a Kaiser-Bessel window, which a program holds while it
	/// lives; null for the box and the triangle.
	std::shared_ptr<const device_table> table;
};

/**
 * @brief Get the voxels a window weighs along each axis.
 *
 * @param window The window.
 * @return std::size_t 1 for the box, 2 for the triangle, and as
 * kaiser_bessel_table::get_tap_count for a Kaiser-Bessel window.
 */
std::size_t get_window_tap_count(const em::gridding_window &window);

/**
 * @brief Make the arguments of a window, with the table of a Kaiser-Bessel
 * window put on the device in a real type, or found there.
 *
 * @param window The window.
 * @param real_type float32 or float64, the type of the table.
 * @param cache The cache that keeps the table, or null.
 * @param ordinal The device.
 * @return device_slice_window The arguments and the table.
 *
 * @throws error If the table could not be put on the device.
 */
device_slice_window make_device_slice_window(
	const em::gridding_window &window,
	numerical_type real_type,
	program_cache *cache,
	int ordinal
);

} // namespace cuda
} // namespace rexlib
