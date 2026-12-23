// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/command_queue.hpp>

#include <memory>

namespace rexlib
{
namespace cpu
{

class thread_pool;

/**
 * @brief CPU implementation of @ref command_queue.
 *
 * It runs the programs that derive from @ref cpu_program, each to its end
 * before @ref submit returns. A program built for this queue also runs on a
 * queue derived from it, which may choose when it runs.
 */
class REXLIB_API cpu_command_queue
	: public command_queue
{
public:
	/**
	 * @brief Construct a queue over a set of threads.
	 *
	 * The pool is named rather than reached for, so that the only thing in
	 * this backend that owns threads is the @ref cpu_device a queue was made
	 * by. Nothing static holds one, which is what keeps the workers being
	 * joined while the program is still running rather than while it is
	 * exiting.
	 *
	 * @param pool The threads the programs submitted here may spread
	 * themselves over.
	 *
	 * @throws std::invalid_argument If @p pool is null.
	 */
	explicit cpu_command_queue(std::shared_ptr<thread_pool> pool);
	cpu_command_queue(const cpu_command_queue &other) = delete;
	cpu_command_queue(cpu_command_queue &&other) = delete;
	~cpu_command_queue() override;

	cpu_command_queue& operator=(const cpu_command_queue &other) = delete;
	cpu_command_queue& operator=(cpu_command_queue &&other) = delete;

	command_token submit(command cmd) override;

	/**
	 * @brief Get the threads this queue runs its programs over.
	 *
	 * @return thread_pool& The pool.
	 */
	thread_pool& get_thread_pool() const noexcept;

private:
	REXLIB_STD_MEMBER_INTERFACE
	std::shared_ptr<thread_pool> m_pool;
};

} // namespace cpu
} // namespace rexlib
