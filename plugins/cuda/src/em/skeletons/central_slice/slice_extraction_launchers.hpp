// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../skeletons/core_map/core_map_launcher.hpp"

#include <rexlib/em/ops/parameters/gridding_profile.hpp>

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What the kernels of a slice extraction take besides the operands:
 * the Kaiser-Bessel window, unused by the box and the triangle.
 */
struct slice_extraction_arguments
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
	/// Voxels along each axis.
	std::int32_t tap_count;
};

/**
 * @brief The kernels that extract slices from prepared volumes.
 *
 * Each is a core map over the slices. Its operands are the slice, then the
 * table of the textures of the prepared volumes in place of the volume
 * (for each volume its point texture and its linear one), the transform
 * and the radial weights. The core of the volume is that of the volume
 * operand.
 */
struct slice_extraction_launchers
{
	/// The window.
	using arguments_type = slice_extraction_arguments;

	/// One output, the slice; three inputs.
	using table_type = core_map_binder_table<arguments_type, 1, 3>;

	/**
	 * @brief Get the kernels of a window.
	 *
	 * @param profile The profile of the window.
	 * @return const table_type& The kernels, by the element type of the
	 * transforms.
	 */
	static const table_type& get(em::gridding_profile profile) noexcept;
};

} // namespace cuda
} // namespace rexlib
