// SPDX-License-Identifier: GPL-3.0-only

#include "pinned_memory_resource.hpp"

#include "caching_allocator/caching_memory_allocator.hpp"
#include "caching_allocator/memory_block_allocator.hpp"
#include "caching_allocator/pinned_memory_source.hpp"

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

// Page locked memory is what the devices compute out of where every one of
// them shares the host's. Elsewhere it is what they reach over the bus where
// every one of them shares an address space with the host, in which case
// every page locked allocation is accessible from every device whatever the
// flags it was made with, and a staging area to transfer through otherwise.
// A machine with no device at all has nothing to share with, and one mixing
// sorts of device is answered by the weakest of them: those that could do
// more lose an optimization, rather than every buffer being promised an
// accessibility that does not hold for all of them.
memory_resource_kind query_pinned_memory_kind() noexcept
{
	int count = 0;
	if (cudaGetDeviceCount(&count) != cudaSuccess || count == 0)
	{
		return memory_resource_kind::host_staging;
	}

	bool integrated = true;
	for (int ordinal = 0; ordinal < count; ++ordinal)
	{
		cudaDeviceProp properties{};
		if (cudaGetDeviceProperties(&properties, ordinal) != cudaSuccess)
		{
			return memory_resource_kind::host_staging;
		}

		if (!properties.unifiedAddressing)
		{
			return memory_resource_kind::host_staging;
		}

		integrated = integrated && properties.integrated;
	}

	return integrated ?
		memory_resource_kind::unified :
		memory_resource_kind::device_mapped;
}

} // anonymous namespace

pinned_memory_resource::pinned_memory_resource()
	: m_kind(query_pinned_memory_kind())
{
}

pinned_memory_resource::~pinned_memory_resource() = default;

memory_resource_kind pinned_memory_resource::get_kind() const noexcept
{
	return m_kind;
}

std::shared_ptr<memory_allocator>
pinned_memory_resource::create_allocator() const
{
	// Mapping page locked memory into the device address space is only
	// worth what it costs where the device would otherwise have to
	// transfer it, which is exactly where it does not share it.
	const bool mapped = (m_kind == memory_resource_kind::unified);
	return std::make_shared<caching_memory_allocator>(
		*this,
		std::make_shared<memory_block_allocator>(
			std::make_unique<pinned_memory_source>(mapped)
		)
	);
}

const pinned_memory_resource& pinned_memory_resource::get()
{
	// Built on first use rather than at load time, since it asks the driver
	// what devices there are, and a plugin is loaded long before anyone has
	// said they want one.
	static const pinned_memory_resource instance;
	return instance;
}

} // namespace cuda
} // namespace rexlib
