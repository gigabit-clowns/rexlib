// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/dynamic_shared_object.h>

#include <cstdint>
#include <vector>

namespace rexlib
{
namespace em
{

/**
 * @brief The table a Kaiser-Bessel window is read from, in double
 * precision, and the numbers a backend builds
 * portable::kaiser_bessel_window from.
 *
 * @see make_kaiser_bessel_table
 */
class REXLIB_API kaiser_bessel_table
{
public:
	/**
	 * @brief Construct a table from its values.
	 *
	 * @param values The window at i / @p step_count of the half-width, for
	 * i from 0 to @p step_count, then two zeros.
	 * @param step_count The number of steps from 0 to the half-width.
	 * Positive.
	 * @param half_width The half-width w, in voxels. Positive.
	 */
	kaiser_bessel_table(
		std::vector<double> values,
		std::int32_t step_count,
		double half_width
	);

	/**
	 * @brief Get the values of the table.
	 *
	 * @return const std::vector<double>& The window at i / step count of
	 * the half-width, for i from 0 to the step count, then two zeros.
	 */
	const std::vector<double>& get_values() const noexcept;

	/**
	 * @brief Get the number of steps from 0 to the half-width.
	 *
	 * @return std::int32_t The step count.
	 */
	std::int32_t get_step_count() const noexcept;

	/**
	 * @brief Get the half-width of the window.
	 *
	 * @return double The half-width w, in voxels.
	 */
	double get_half_width() const noexcept;

	/**
	 * @brief Get the number of steps per voxel of distance.
	 *
	 * @return double The step count divided by the half-width, in double
	 * precision.
	 */
	double get_scale() const noexcept;

	/**
	 * @brief Get the number of voxels a sample is placed on.
	 *
	 * @return std::int32_t 2w rounded up. The last voxel may receive a
	 * weight of 0.
	 */
	std::int32_t get_tap_count() const noexcept;

private:
	REXLIB_STD_MEMBER_INTERFACE
	std::vector<double> m_values;
	std::int32_t m_step_count;
	double m_half_width;
};

} // namespace em
} // namespace rexlib
