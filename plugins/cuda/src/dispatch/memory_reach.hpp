// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/memory_resource_kind.hpp>

namespace rexlib
{

class memory_resource;

namespace cuda
{

/**
 * @brief How a device reaches the memory of an operand.
 */
enum class memory_reach
{
	/// Its own memory, or the host's where the two are the same memory.
	direct,

	/// Host memory it reads and writes across the bus.
	over_bus,

	/// Host memory it cannot address, which only the host can copy from and
	/// to.
	host_only,

	/// Memory it can neither address nor have the host copy: another
	/// device's.
	unreachable,
};

/**
 * @brief Tell how a device reaches the memory of a resource.
 *
 * Only the memory of this backend's own resources is ever reached directly
 * or across the bus. The host memory of any other resource is reached only
 * by the host.
 *
 * @param resource The memory resource of the operand. May be nullptr, which
 * is unreachable.
 * @param ordinal Ordinal of the device.
 * @return memory_reach How the device reaches it.
 */
memory_reach reach_memory(
	const memory_resource *resource,
	int ordinal
) noexcept;

/**
 * @brief Tell whether only the host reaches the memory of a resource,
 * whichever device asks.
 *
 * @param resource The memory resource of the operand. May be nullptr.
 * @return true It is host memory that no device reaches.
 * @return false A device reaches it, or nothing does.
 */
bool is_host_only(const memory_resource *resource) noexcept;

/**
 * @brief Tell how a device reaches page locked memory of a given kind.
 *
 * @param kind The kind the page locked memory reports.
 * @return memory_reach How every device reaches it.
 */
memory_reach reach_pinned_memory(memory_resource_kind kind) noexcept;

} // namespace cuda
} // namespace rexlib
