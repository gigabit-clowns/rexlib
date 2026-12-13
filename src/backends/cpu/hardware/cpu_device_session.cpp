// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/backends/cpu/hardware/cpu_device_session.hpp>

#include "cpu_device_properties.hpp"

#include <rexlib/backends/cpu/hardware/cpu_device.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/hardware/device_session.hpp>

#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cpu
{

namespace
{

std::shared_ptr<device_session>
create_session_over(std::shared_ptr<thread_pool> pool)
{
	return std::make_shared<device_session>(
		std::make_shared<cpu_device>(std::move(pool)),
		make_cpu_device_properties()
	);
}

} // namespace

std::shared_ptr<device_session>
create_cpu_device_session(std::size_t thread_count)
{
	if (thread_count == 0)
	{
		throw std::invalid_argument("A device needs at least one thread");
	}

	return create_session_over(
		std::make_shared<thread_pool>(thread_count - 1)
	);
}

std::shared_ptr<device_session> create_cpu_device_session()
{
	return create_session_over(
		std::make_shared<thread_pool>(
			thread_pool::get_default_worker_count()
		)
	);
}

} // namespace cpu
} // namespace rexlib
