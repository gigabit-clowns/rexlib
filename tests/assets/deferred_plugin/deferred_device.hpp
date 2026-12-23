// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/hardware/device.hpp>

#include <memory>

namespace rexlib
{

/**
 * @brief The CPU, with queues that run a command when it is first waited
 * for.
 */
class deferred_device final
	: public device
{
public:
	deferred_device();

	const memory_resource&
	get_memory_resource(memory_resource_affinity affinity) const override;

	std::shared_ptr<command_queue> create_command_queue() const override;

private:
	std::shared_ptr<cpu::thread_pool> m_pool;
};

} // namespace rexlib
