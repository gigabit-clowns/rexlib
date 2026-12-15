// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <array>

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
		const std::array<double, 3> &x_row,
		const std::array<double, 3> &y_row,
		double scale
	) noexcept;

	/**
	 * @brief Get the step of the volume frequency per unit of k_x.
	 *
	 * @return const std::array<double, 3>& X, by axis of the volume: x, y,
	 * z.
	 */
	REXLIB_PORTABLE_FUNCTION
	const std::array<double, 3>& get_x_step() const noexcept;

	/**
	 * @brief Get the step of the volume frequency per unit of k_y.
	 *
	 * @return const std::array<double, 3>& Y, by axis of the volume: x, y,
	 * z.
	 */
	REXLIB_PORTABLE_FUNCTION
	const std::array<double, 3>& get_y_step() const noexcept;

private:
	std::array<double, 3> m_x_step;
	std::array<double, 3> m_y_step;
};

} // namespace portable
} // namespace rexlib

#include "slice_frame.inl"
