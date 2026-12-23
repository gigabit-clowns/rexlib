// SPDX-License-Identifier: GPL-3.0-only

#include "deferred_command_queue.hpp"

#include "deferred_command.hpp"

#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_token.hpp>

#include <utility>

namespace rexlib
{

deferred_command_queue::deferred_command_queue(
	std::shared_ptr<cpu::thread_pool> pool
)
	: cpu::cpu_command_queue(pool)
	, m_runner(std::make_shared<cpu::cpu_command_queue>(std::move(pool)))
{
}

command_token deferred_command_queue::submit(command cmd)
{
	return command_token(
		std::make_shared<deferred_command>(m_runner, std::move(cmd)),
		0
	);
}

} // namespace rexlib
