// SPDX-License-Identifier: GPL-3.0-only

#include "memory_reach.hpp"

#include "../hardware/device_memory_resource.hpp"
#include "../hardware/pinned_memory_resource.hpp"

#include <rexlib/core/hardware/memory_resource.hpp>

namespace rexlib
{
namespace cuda
{

memory_reach reach_memory(
	const memory_resource *resource,
	int ordinal
) noexcept
{
	if (!resource)
	{
		return memory_reach::unreachable;
	}

	const auto *device = dynamic_cast<const device_memory_resource*>(resource);
	if (device)
	{
		return device->get_ordinal() == ordinal ?
			memory_reach::direct :
			memory_reach::unreachable;
	}

	if (dynamic_cast<const pinned_memory_resource*>(resource))
	{
		return reach_pinned_memory(resource->get_kind());
	}

	return is_host_accessible(resource->get_kind()) ?
		memory_reach::host_only :
		memory_reach::unreachable;
}

bool is_host_only(const memory_resource *resource) noexcept
{
	if (!resource || dynamic_cast<const device_memory_resource*>(resource))
	{
		return false;
	}

	if (dynamic_cast<const pinned_memory_resource*>(resource))
	{
		return reach_pinned_memory(resource->get_kind()) ==
			memory_reach::host_only;
	}

	return is_host_accessible(resource->get_kind());
}

memory_reach reach_pinned_memory(memory_resource_kind kind) noexcept
{
	switch (kind)
	{
	case memory_resource_kind::unified:
		return memory_reach::direct;
	case memory_resource_kind::device_mapped:
		return memory_reach::over_bus;
	default:
		return memory_reach::host_only;
	}
}

} // namespace cuda
} // namespace rexlib
