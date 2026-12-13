// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/dynamic_shared_object.h>

#include <cstddef>
#include <memory>

namespace rexlib
{

class device_session;

namespace cpu
{

/**
 * @brief Create a session on the CPU over a pool of threads of its own.
 *
 * The device is a @ref cpu_device over a @ref thread_pool of
 * `thread_count - 1` workers, and the properties are those
 * @ref device_backend::get_device_properties reports for the CPU. Every call
 * creates a new session, and so new threads, as
 * @ref device_service::create_device_session does.
 *
 * @param thread_count Threads a program runs over, the calling thread
 * included.
 * @return std::shared_ptr<device_session> The session, never null.
 *
 * @throws std::invalid_argument if @p thread_count is zero.
 */
REXLIB_API
std::shared_ptr<device_session>
create_cpu_device_session(std::size_t thread_count);

/**
 * @brief Create a session on the CPU over a pool of the default size.
 *
 * The same as @ref create_cpu_device_session(std::size_t), over
 * @ref thread_pool::get_default_worker_count workers.
 *
 * @return std::shared_ptr<device_session> The session, never null.
 */
REXLIB_API
std::shared_ptr<device_session> create_cpu_device_session();

} // namespace cpu
} // namespace rexlib
