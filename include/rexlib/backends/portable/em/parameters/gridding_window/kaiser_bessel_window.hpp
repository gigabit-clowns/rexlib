// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief A Kaiser-Bessel window, at one sample, read from a table.
 *
 * The weight of a voxel at a distance d from the sample is
 * I0(beta sqrt(1 - (d / w)^2)) / I0(beta) for |d| < w, and 0 from w on. It
 * is read from a table of the window at step_count + 1 evenly spaced
 * distances from 0 to w, followed by two zeros, with linear interpolation
 * between its entries. The table is derived on the host; this is a view
 * over it, which it does not own.
 *
 * It places one sample. How a run of them is placed is each backend's own.
 *
 * @tparam T The type of the positions and the weights.
 *
 * @see em::gridding_profile::kaiser_bessel
 */
template <typename T>
class kaiser_bessel_window
{
public:
	/**
	 * @brief Construct the view of a table.
	 *
	 * @param table The step_count + 3 entries: the window at i / step_count
	 * of the half-width for i from 0 to step_count, then two zeros. It
	 * outlives the view.
	 * @param step_count The number of steps from 0 to the half-width.
	 * Positive.
	 * @param scale The number of steps per voxel of distance, step_count / w.
	 * @param half_width The half-width w, in voxels.
	 * @param tap_count The number of voxels a sample is placed on, 2w
	 * rounded up.
	 */
	REXLIB_PORTABLE_FUNCTION
	kaiser_bessel_window(
		const T *table,
		std::int32_t step_count,
		T scale,
		T half_width,
		std::int32_t tap_count
	) noexcept;

	/**
	 * @brief Get the number of voxels a sample is placed on.
	 *
	 * @return std::int32_t 2w rounded up. The last voxel may receive a
	 * weight of 0.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::int32_t get_tap_count() const noexcept;

	/**
	 * @brief Get the half-width of the window.
	 *
	 * @return T The half-width, in voxels.
	 */
	REXLIB_PORTABLE_FUNCTION
	T get_half_width() const noexcept;

	/**
	 * @brief Get the first voxel a sample is placed on.
	 *
	 * @param coordinate The position of the sample along the axis, in
	 * voxels. Within the range of std::int32_t.
	 * @return std::int32_t The lowest voxel within the half-width of the
	 * sample.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::int32_t get_first_voxel(T coordinate) const noexcept;

	/**
	 * @brief Get the weight of a voxel of a sample.
	 *
	 * @param first The first voxel of the sample, from get_first_voxel().
	 * @param tap The voxel, first + tap, from 0 to get_tap_count() - 1.
	 * @param coordinate The position of the sample.
	 * @return T The window at the distance of the voxel from the sample.
	 */
	REXLIB_PORTABLE_FUNCTION
	T get_weight(
		std::int32_t first,
		std::int32_t tap,
		T coordinate
	) const noexcept;

	/**
	 * @brief Evaluate the window at a distance.
	 *
	 * @param distance The signed distance from the sample, in voxels.
	 * @return T The weight. 0 at and beyond the half-width, and for a
	 * distance that is not a number.
	 */
	REXLIB_PORTABLE_FUNCTION
	T evaluate(T distance) const noexcept;

private:
	const T *m_table;
	std::int32_t m_step_count;
	T m_scale;
	T m_half_width;
	std::int32_t m_tap_count;
};

} // namespace portable
} // namespace rexlib

#include "kaiser_bessel_window.inl"
