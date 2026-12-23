// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/backends/cpu/hardware/cpu_device.hpp>

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>

#include <core/hardware/host_memory/host_memory_resource.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

cpu_device::cpu_device(std::shared_ptr<thread_pool> pool)
	: m_pool(
		pool
			? std::move(pool)
			: std::make_shared<thread_pool>(
				thread_pool::get_default_worker_count()
			)
	)
{
}

cpu_device::~cpu_device() = default;

const memory_resource&
cpu_device::get_memory_resource(memory_resource_affinity /*affinity*/) const
{
	return host_memory_resource::get();
}

std::shared_ptr<command_queue> cpu_device::create_command_queue() const
{
	// A fresh queue every time, all of them over the one pool this device
	// owns. The only state a queue holds is that pool, so two of them are
	// interchangeable, and handing out a new one costs an allocation rather
	// than the threads.
	return std::make_shared<cpu_command_queue>(m_pool);
}

const std::shared_ptr<thread_pool>& cpu_device::get_thread_pool() const noexcept
{
	return m_pool;
}

} // namespace cpu
} // namespace rexlib
