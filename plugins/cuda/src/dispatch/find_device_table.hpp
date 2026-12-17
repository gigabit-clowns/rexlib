// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../hardware/device_table.hpp"

#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/span.hpp>

#include <memory>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Get a table of values from the cache, making it on the device and
 * keeping it when missing.
 *
 * Two builders that miss at once each make one, and the cache keeps either.
 *
 * @tparam T The type of the values.
 * @tparam MakeValues Invoked with nothing, returns the values as a
 * `std::vector<T>`. Called only when the table is missing.
 * @param cache The cache, or null for a table of the caller's own.
 * @param key What the values are. It names the device, since a cache serves
 * every device of a dispatcher. Not null.
 * @param ordinal Ordinal of the device.
 * @param make_values Makes the values.
 * @return std::shared_ptr<const device_table> The table.
 *
 * @throws std::bad_alloc If the device has no memory for the values.
 * @throws error If they could not be copied.
 */
template <typename T, typename MakeValues>
std::shared_ptr<const device_table> find_device_table(
	program_cache *cache,
	std::unique_ptr<const program_cache_key> key,
	int ordinal,
	MakeValues &&make_values
);

/**
 * @brief Get a table of values from the cache by the values themselves,
 * making it on the device and keeping it when missing.
 *
 * For values a build derives on every call anyway, such as the offsets of
 * an insertion: their key, a @ref device_table_values_key, is exact by
 * construction, and a repeated build neither allocates, copies nor waits.
 *
 * @tparam T The type of the values.
 * @param cache The cache, or null for a table of the caller's own.
 * @param ordinal Ordinal of the device.
 * @param values The values.
 * @return std::shared_ptr<const device_table> The table.
 *
 * @throws std::bad_alloc If the device has no memory for the values.
 * @throws error If they could not be copied.
 */
template <typename T>
std::shared_ptr<const device_table> find_device_table(
	program_cache *cache,
	int ordinal,
	span<const T> values
);

} // namespace cuda
} // namespace rexlib

#include "find_device_table.inl"
