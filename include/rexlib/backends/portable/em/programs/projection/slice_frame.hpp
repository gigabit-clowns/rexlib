// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Where the frequencies of a slice land in the spectrum of a volume.
 *
 * A slice frequency (k_x, k_y) lands on K = k_x X + k_y Y, where X and Y
 * are the first two rows of A, the linear part of the transform of the
 * slice, scaled by N / n, the ratio of the extents of the volume and the
 * slice. Each step is computed in double precision.
 *
 * It holds the steps. How a backend computes K from them is its own, since
 * it has to be the same, bit for bit, on every backend that reads the
 * volume at K.
 *
 * @see em::extract_slices_operation
 */
class slice_frame
{
public:
	/**
	 * @brief Construct the frame of a slice.
	 *
	 * @param x_row The first row of A, (A00, A01, A02).
	 * @param y_row The second row of A, (A10, A11, A12).
	 * @param scale The ratio N / n of the extent of the volume to the extent
	 * of the slice.
	 */
	REXLIB_PORTABLE_FUNCTION
	slice_frame(
		const double (&x_row)[3],
		const double (&y_row)[3],
		double scale
	) noexcept;

	/**
	 * @brief Get the step of the volume frequency per unit of k_x.
	 *
	 * @param axis The axis of the volume: 0 for x, 1 for y, 2 for z.
	 * @return double The component of X along it.
	 */
	REXLIB_PORTABLE_FUNCTION
	double get_x_step(int axis) const noexcept;

	/**
	 * @brief Get the step of the volume frequency per unit of k_y.
	 *
	 * @param axis The axis of the volume: 0 for x, 1 for y, 2 for z.
	 * @return double The component of Y along it.
	 */
	REXLIB_PORTABLE_FUNCTION
	double get_y_step(int axis) const noexcept;

private:
	double m_x_step[3];
	double m_y_step[3];
};

} // namespace portable
} // namespace rexlib

#include "slice_frame.inl"
