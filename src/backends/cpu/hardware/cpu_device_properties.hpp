// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/device_properties.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Make the properties of the CPU device.
 *
 * @return device_properties The properties of the only CPU device.
 */
device_properties make_cpu_device_properties();

} // namespace cpu
} // namespace rexlib
