// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cuda
{

/**
 * @brief What the launches on one device are sized by.
 *
 * Asked of the driver once per device and shared by its queues.
 */
class device_profile
{
public:
	/**
	 * @brief Describe a device.
	 *
	 * @param multiprocessor_count Number of multiprocessors of the device. Not
	 * zero.
	 * @param max_grid_size Largest number of blocks along the first axis of a
	 * grid. Not zero.
	 */
	device_profile(
		unsigned multiprocessor_count,
		unsigned max_grid_size
	) noexcept;

	/**
	 * @brief Get the number of multiprocessors.
	 *
	 * @return unsigned The number of multiprocessors. Never zero.
	 */
	unsigned get_multiprocessor_count() const noexcept;

	/**
	 * @brief Get the largest number of blocks along the first axis of a grid.
	 *
	 * @return unsigned The largest number of blocks. Never zero.
	 */
	unsigned get_max_grid_size() const noexcept;

	/**
	 * @brief Ask the driver for the profile of a device.
	 *
	 * @param ordinal Ordinal of the device.
	 * @return device_profile The profile of the device.
	 *
	 * @throws error If the driver cannot describe the device.
	 */
	static device_profile query(int ordinal);

private:
	unsigned m_multiprocessor_count;
	unsigned m_max_grid_size;
};

} // namespace cuda
} // namespace rexlib
