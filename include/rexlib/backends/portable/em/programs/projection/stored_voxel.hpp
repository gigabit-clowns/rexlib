// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <array>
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

/**
 * @brief The voxels of the full spectrum that one element of a half
 * spectrum holds as it is.
 *
 * Each axis has one or two frequencies, and the voxels are every
 * combination of them.
 */
struct voxel_aliases
{
	/// The frequencies along x: the first x_count are used.
	std::array<std::int32_t, 2> x;
	/// The frequencies along y: the first y_count are used.
	std::array<std::int32_t, 2> y;
	/// The frequencies along z: the first z_count are used.
	std::array<std::int32_t, 2> z;
	/// The number of frequencies along x, 1 or 2.
	std::int32_t x_count;
	/// The number of frequencies along y, 1 or 2.
	std::int32_t y_count;
	/// The number of frequencies along z, 1 or 2.
	std::int32_t z_count;
};

/**
 * @brief Find the voxels of the full spectrum that an element of a half
 * spectrum holds unconjugated: the inverse of find_stored_voxel.
 *
 * Along y and z the index i is the frequency i when i <= N / 2, and
 * i - N when i >= N - N / 2: both for i = N / 2 of an even N. Along x the
 * index is the frequency, and for an even N the index N / 2 is also the
 * frequency -N / 2. The voxels a half spectrum holds conjugated, those with
 * g_x < 0 but for -N / 2, are not among them.
 *
 * @param extent The extent N of the volume. Positive.
 * @param x The index of the element along x, in [0, N / 2].
 * @param y The index of the element along y, in [0, N).
 * @param z The index of the element along z, in [0, N).
 * @return voxel_aliases The frequencies of the voxels along each axis.
 */
REXLIB_PORTABLE_FUNCTION
voxel_aliases find_voxel_aliases(
	std::int32_t extent,
	std::int32_t x,
	std::int32_t y,
	std::int32_t z
) noexcept;

} // namespace portable
} // namespace rexlib

#include "stored_voxel.inl"
