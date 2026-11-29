// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <atomic>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A flag one holder at a time can raise.
 *
 * An attempt to raise a raised flag fails for every thread, the one holding
 * it included. It meets the requirements `std::unique_lock` has of a mutex
 * it is asked to try to lock.
 */
class busy_flag
{
public:
	busy_flag() noexcept;
	busy_flag(const busy_flag &other) = delete;
	busy_flag(busy_flag &&other) = delete;
	~busy_flag() = default;

	busy_flag& operator=(const busy_flag &other) = delete;
	busy_flag& operator=(busy_flag &&other) = delete;

	/**
	 * @brief Raise the flag if it is lowered.
	 *
	 * @return bool True if this call raised the flag.
	 */
	bool try_lock() noexcept;

	/**
	 * @brief Lower the flag.
	 *
	 * The flag must have been raised by the caller.
	 */
	void unlock() noexcept;

private:
	std::atomic<bool> m_raised;
};

} // namespace cpu
} // namespace rexlib
