// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/portable/annotations.hpp>
#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp>

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The machine epsilon of a real type, for code a kernel runs.
 */
template <typename T>
struct insertion_epsilon;

template <>
struct insertion_epsilon<float>
{
	/// 2^-23.
	static constexpr float value = 1.1920928955078125e-7f;
};

template <>
struct insertion_epsilon<double>
{
	/// 2^-52.
	static constexpr double value = 2.220446049250313080847e-16;
};

/**
 * @brief The geometry of a slice that a gather inserts, as each voxel
 * bounds the samples that may reach it.
 *
 * The sample k = (k_x, k_y) of the full spectrum of a slice lands on
 * K = k_x x_step + k_y y_step, computed as the CPU computes it: the row's
 * base (T)(k_y y_step) and the step x_step rounded to T, then the product
 * and the sum each rounded. A window reaches the voxel g from K when
 * |g_d - K_d| <= its reach along every axis. Every bound here admits more
 * than that, by the rounding of K and of its own arithmetic in T, so that
 * the window's own placement decides which samples reach g.
 *
 * @tparam T The real type of the slice.
 */
template <typename T>
struct slice_insertion_geometry
{
	/// The step per k_x, rounded to T as the CPU rounds it.
	T x_step[3];
	/// The row of the pseudo-inverse of [x_step y_step] that gives k_y
	/// from a point of the plane. Unused unless rank is 2.
	T py[3];
	/// How far from py . g the k_y of a sample that reaches g may lie.
	T py_spread;
	/// 1 / x_step along each axis, or 0 along an axis whose step is too
	/// small for the bound it gives to be of use.
	T inverse_x_step[3];
	/// The unit normal of the plane. Unused unless rank is 2.
	T normal[3];
	/// How far from the plane a voxel that a sample reaches may lie.
	T normal_limit;
	/// How far from 0 along each axis a voxel that a sample reaches may
	/// lie.
	T disc[3];
	/// The reach of the window, widened by the rounding of K.
	T reach;
	/// A relative rounding of the bounds' own arithmetic in T.
	T slack;
	/// 2 when the steps span a plane; 0 otherwise, when k_y is not
	/// bounded from g and no voxel is tested against a plane.
	std::int32_t rank;
	/// Whether the frame is finite. A slice that is not inserts nothing.
	std::int32_t active;
};

/**
 * @brief Make the geometry of a slice.
 *
 * @param frame The frame of the slice, in double, as the CPU builds it.
 * @param slice_extent The extent n of the slice.
 * @param volume_extent The extent N of the volume.
 * @param window_reach How far from a sample along an axis the voxels its
 * window is placed on lie: the tap count less the half-width.
 * @return slice_insertion_geometry<T> The geometry.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
slice_insertion_geometry<T> make_slice_insertion_geometry(
	const portable::slice_frame &frame,
	std::int32_t slice_extent,
	std::int32_t volume_extent,
	double window_reach
) noexcept;

/**
 * @brief Tell whether a slice may reach a voxel of a box of the full
 * spectrum.
 *
 * @param geometry The geometry of the slice.
 * @param low The lowest frequency of the box along each axis.
 * @param high The highest frequency of the box along each axis.
 * @return bool False only when no sample of the slice reaches the box.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
bool slice_meets_box(
	const slice_insertion_geometry<T> &geometry,
	const std::int32_t *low,
	const std::int32_t *high
) noexcept;

/**
 * @brief Tell whether a slice may reach a voxel of the full spectrum by
 * the plane alone: slice_meets_box's test of a box of one voxel without
 * the bounds of the disc, which costs a kernel fewer registers.
 *
 * @param geometry The geometry of the slice.
 * @param g_x The voxel's frequency along x.
 * @param g_y The voxel's frequency along y.
 * @param g_z The voxel's frequency along z.
 * @return bool False only when no sample of the slice reaches the voxel.
 */
template <typename T>
REXLIB_PORTABLE_FUNCTION
bool slice_meets_voxel(
	const slice_insertion_geometry<T> &geometry,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z
) noexcept;

} // namespace cuda
} // namespace rexlib

#include "slice_insertion_geometry.inl"
