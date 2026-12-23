// SPDX-License-Identifier: GPL-3.0-only

#include "deferred_device.hpp"

#include "deferred_command_queue.hpp"

#include <rexlib/core/hardware/memory_resource.hpp>

namespace rexlib
{

deferred_device::deferred_device()
	: m_pool(
		std::make_shared<cpu::thread_pool>(
			cpu::thread_pool::get_default_worker_count()
		)
	)
{
}

const memory_resource& deferred_device::get_memory_resource(
	memory_resource_affinity /*affinity*/
) const
{
	return get_host_memory_resource();
}

std::shared_ptr<command_queue> deferred_device::create_command_queue() const
{
	return std::make_shared<deferred_command_queue>(m_pool);
}

} // namespace rexlib
