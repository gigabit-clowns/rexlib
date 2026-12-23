// SPDX-License-Identifier: GPL-3.0-only

#include "deferred_command.hpp"

#include <thread>
#include <utility>

namespace rexlib
{

namespace
{

/**
 * @brief Run a command on a thread of its own, and release it on this one.
 *
 * @return What the command threw, or null.
 */
std::exception_ptr run(
	const std::shared_ptr<command_queue> runner,
	const command cmd
)
{
	std::exception_ptr error;
	try
	{
		std::thread thread(
			[&runner, &cmd, &error]
			{
				try
				{
					runner->submit(cmd);
				}
				catch (...)
				{
					error = std::current_exception();
				}
			}
		);
		thread.join();
	}
	catch (...)
	{
		error = std::current_exception();
	}
	return error;
}

} // anonymous namespace

deferred_command::deferred_command(
	std::shared_ptr<command_queue> runner,
	command cmd
)
	: m_state(state::held)
	, m_runner(std::move(runner))
	, m_command(std::move(cmd))
{
}

void deferred_command::wait(std::size_t /*id*/) const
{
	std::unique_lock<std::mutex> lock(m_mutex);
	if (m_state == state::held)
	{
		m_state = state::running;
		lock.unlock();
		auto error = run(std::move(m_runner), std::move(m_command));
		lock.lock();

		m_error = std::move(error);
		m_state = state::finished;
		m_finished.notify_all();
	}

	m_finished.wait(lock, [this] { return m_state == state::finished; });
	if (m_error)
	{
		std::rethrow_exception(m_error);
	}
}

bool deferred_command::is_complete(std::size_t /*id*/) const
{
	const std::lock_guard<std::mutex> lock(m_mutex);
	return m_state == state::finished;
}

} // namespace rexlib
