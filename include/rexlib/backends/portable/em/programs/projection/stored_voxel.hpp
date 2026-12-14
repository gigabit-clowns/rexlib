// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief Where the half spectrum of a cubic volume stores a voxel of its
 * full spectrum.
 */
struct stored_voxel
{
	/// Whether the volume holds the voxel: false beyond N / 2 along an axis.
	bool present;
	/// Whether the voxel is the conjugate of the stored element.
	bool conjugated;
	/// The index of the stored element along x, in [0, N / 2].
	std::int32_t x;
	/// The index of the stored element along y, in [0, N).
	std::int32_t y;
	/// The index of the stored element along z, in [0, N).
	std::int32_t z;
};

/**
 * @brief Find the element of a half spectrum that holds a voxel of the full
 * spectrum.
 *
 * The half spectrum of extent N holds the voxels with g_x >= 0, at the
 * index g wrapped into [0, N) along y and z. A voxel with g_x < 0 is the
 * conjugate of the voxel at -g, with one exception: for an even N, the
 * frequencies N / 2 and -N / 2 are the same element along every axis, so a
 * voxel with g_x = -N / 2 is the element (N / 2, g_y, g_z) as it is. The
 * volume holds no voxel beyond N / 2 in magnitude along any axis.
 *
 * Extraction reads the volume by this rule and insertion scatters into it
 * by the same.
 *
 * @param extent The extent N of the volume. Positive.
 * @param g_x The frequency along x.
 * @param g_y The frequency along y.
 * @param g_z The frequency along z.
 * @return stored_voxel The element, and whether to conjugate it.
 *
 * @see em::extract_slices_operation
 */
REXLIB_PORTABLE_FUNCTION
stored_voxel find_stored_voxel(
	std::int32_t extent,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z
) noexcept;

} // namespace portable
} // namespace rexlib

#include "stored_voxel.inl"
