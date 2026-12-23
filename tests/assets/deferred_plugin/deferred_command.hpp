// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/command_timeline.hpp>

#include <condition_variable>
#include <cstddef>
#include <exception>
#include <memory>
#include <mutex>

namespace rexlib
{

/**
 * @brief The timeline of a single command, which runs when it is first
 * waited for.
 *
 * It runs once, on a thread of its own. Whoever waits meanwhile blocks until
 * it ends. When it fails, every wait throws what it threw.
 *
 * The buffers and the tokens of the command are released when it has run,
 * on the thread that waited for it first. A command nobody waits for never
 * runs.
 */
class deferred_command final
	: public command_timeline
{
public:
	/**
	 * @brief Hold a command back.
	 *
	 * @param runner The queue the command is submitted to when it runs. It
	 * finishes a command before it returns from its submission.
	 * @param cmd The command.
	 */
	deferred_command(std::shared_ptr<command_queue> runner, command cmd);

	void wait(std::size_t id) const override;
	bool is_complete(std::size_t id) const override;

private:
	enum class state
	{
		held,
		running,
		finished
	};

	mutable std::mutex m_mutex;
	mutable std::condition_variable m_finished;
	mutable state m_state;
	mutable std::shared_ptr<command_queue> m_runner;
	mutable command m_command;
	mutable std::exception_ptr m_error;
};

} // namespace rexlib
