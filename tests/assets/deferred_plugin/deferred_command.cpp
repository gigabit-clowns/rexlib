// SPDX-License-Identifier: GPL-3.0-only

#include "deferred_command.hpp"

#include <chrono>
#include <utility>

namespace rexlib
{

namespace
{

std::shared_future<void> defer(
	std::shared_ptr<command_queue> runner,
	command cmd
)
{
	return std::async(
		std::launch::deferred,
		[runner = std::move(runner), cmd = std::move(cmd)] () mutable
		{
			// Released here, once it has run, on the thread that waits.
			const auto running = std::move(cmd);
			std::async(
				std::launch::async,
				[&runner, &running] { runner->submit(running); }
			).get();
		}
	).share();
}

} // anonymous namespace

deferred_command::deferred_command(
	std::shared_ptr<command_queue> runner,
	command cmd
)
	: m_result(defer(std::move(runner), std::move(cmd)))
{
}

void deferred_command::wait(std::size_t /*id*/) const
{
	// A copy for each thread that waits, as a shared future asks for.
	const auto result = m_result;
	result.get();
}

bool deferred_command::is_complete(std::size_t /*id*/) const
{
	const auto result = m_result;
	return
		result.wait_for(std::chrono::seconds(0)) ==
		std::future_status::ready;
}

} // namespace rexlib
