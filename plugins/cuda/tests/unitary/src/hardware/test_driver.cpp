// SPDX-License-Identifier: GPL-3.0-only

#include "test_driver.hpp"

#include <hardware/device_profile.hpp>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

bool has_test_device() noexcept
{
	int count = 0;
	return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
}

std::shared_ptr<const device_profile> make_test_device_profile()
{
	return std::make_shared<const device_profile>(device_profile::query(0));
}

} // namespace cuda
} // namespace rexlib
