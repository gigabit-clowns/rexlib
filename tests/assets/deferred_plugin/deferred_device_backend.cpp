// SPDX-License-Identifier: GPL-3.0-only

#include "deferred_device_backend.hpp"

#include "deferred_device.hpp"

#include <rexlib/core/hardware/device_type.hpp>

#include <stdexcept>

namespace rexlib
{

std::string deferred_device_backend::get_name() const
{
	return "deferred";
}

version deferred_device_backend::get_version() const
{
	return version(1, 0, 0);
}

void deferred_device_backend::enumerate_devices(
	std::vector<std::size_t> &ids
) const
{
	ids = { 0 };
}

bool deferred_device_backend::get_device_properties(
	std::size_t id,
	device_properties &desc
) const
{
	if (id != 0)
	{
		return false;
	}

	desc.set_type(device_type::cpu);
	desc.set_name("deferred");
	return true;
}

std::shared_ptr<device>
deferred_device_backend::create_device(std::size_t id) const
{
	if (id != 0)
	{
		throw std::invalid_argument(
			"The deferred backend has one device, numbered 0."
		);
	}

	return std::make_shared<deferred_device>();
}

} // namespace rexlib
