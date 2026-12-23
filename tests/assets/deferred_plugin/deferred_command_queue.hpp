// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>

#include <memory>

namespace rexlib
{

/**
 * @brief A queue of the CPU that runs a command when it is first waited for.
 *
 * It keeps no order between its commands other than the one their
 * dependencies ask for.
 */
class deferred_command_queue final
	: public cpu::cpu_command_queue
{
public:
	explicit deferred_command_queue(std::shared_ptr<cpu::thread_pool> pool);

	command_token submit(command cmd) override;

private:
	std::shared_ptr<command_queue> m_runner;
};

} // namespace rexlib
