// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <memory>

namespace rexlib
{
namespace cuda
{

class device_profile;

/**
 * @brief Check whether the tests can reach a CUDA device.
 *
 * What only the driver can answer is tested on a device, and skipped where
 * there is none.
 *
 * @return true There is at least one device.
 * @return false There is none, or the driver could not be asked.
 */
bool has_test_device() noexcept;

/**
 * @brief Get the profile of the first device, for the queues of the tests.
 *
 * Needs a device.
 *
 * @return std::shared_ptr<const device_profile> The profile. Never null.
 */
std::shared_ptr<const device_profile> make_test_device_profile();

} // namespace cuda
} // namespace rexlib
