// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/frequency_bounds.hpp>
#include <backends/cpu/em/skeletons/central_slice/frequency_interval.hpp>
#include <backends/cpu/em/skeletons/central_slice/tap_range.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A box of the stored half spectrum of a volume: a range of
 * frequencies along each axis.
 *
 * The frequencies of the box along an axis are all of one sign, so that
 * the axis maps a frequency to its stored index by one offset: 0 for a
 * frequency of 0 and above, N below. With an even N, the frequency -N / 2
 * is thereby stored where N / 2 is.
 */
class volume_box
{
public:
	/**
	 * @brief Construct a box.
	 *
	 * @param extent The extent N of the volume.
	 * @param z The frequencies of the box along z, all of one sign.
	 * @param y The frequencies of the box along y, all of one sign.
	 * @param x The frequencies of the box along x, all of one sign.
	 */
	volume_box(
		std::size_t extent,
		const frequency_interval &z,
		const frequency_interval &y,
		const frequency_interval &x
	) noexcept;

	/**
	 * @brief Clip the taps of a sample along x to the box.
	 *
	 * @param first The first voxel of the sample along x.
	 * @param count The number of taps of the sample.
	 * @return tap_range The taps that land in the box.
	 */
	tap_range clip_x(std::ptrdiff_t first, std::ptrdiff_t count) const noexcept;

	/**
	 * @brief Clip the taps of a sample along y to the box.
	 *
	 * @param first The first voxel of the sample along y.
	 * @param count The number of taps of the sample.
	 * @return tap_range The taps that land in the box.
	 */
	tap_range clip_y(std::ptrdiff_t first, std::ptrdiff_t count) const noexcept;

	/**
	 * @brief Clip the taps of a sample along z to the box.
	 *
	 * @param first The first voxel of the sample along z.
	 * @param count The number of taps of the sample.
	 * @return tap_range The taps that land in the box.
	 */
	tap_range clip_z(std::ptrdiff_t first, std::ptrdiff_t count) const noexcept;

	/**
	 * @brief Get the stored index of a frequency of the box along x.
	 *
	 * @param frequency The frequency.
	 * @return std::ptrdiff_t The stored index.
	 */
	std::ptrdiff_t get_stored_x(std::ptrdiff_t frequency) const noexcept;

	/**
	 * @brief Get the stored index of a frequency of the box along y.
	 *
	 * @param frequency The frequency.
	 * @return std::ptrdiff_t The stored index.
	 */
	std::ptrdiff_t get_stored_y(std::ptrdiff_t frequency) const noexcept;

	/**
	 * @brief Get the stored index of a frequency of the box along z.
	 *
	 * @param frequency The frequency.
	 * @return std::ptrdiff_t The stored index.
	 */
	std::ptrdiff_t get_stored_z(std::ptrdiff_t frequency) const noexcept;

	/**
	 * @brief Get the frequencies a sample may land on and still reach the
	 * box.
	 *
	 * @param margin The reach of a sample along each axis, in voxels.
	 * @return frequency_bounds The box, widened by the margin.
	 */
	frequency_bounds get_reach(double margin) const noexcept;

private:
	frequency_interval m_z;
	frequency_interval m_y;
	frequency_interval m_x;
	std::ptrdiff_t m_z_offset;
	std::ptrdiff_t m_y_offset;
	std::ptrdiff_t m_x_offset;
};

} // namespace cpu
} // namespace rexlib

#include "volume_box.inl"
