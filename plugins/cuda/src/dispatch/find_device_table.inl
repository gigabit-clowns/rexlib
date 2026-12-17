// SPDX-License-Identifier: GPL-3.0-only

#include "find_device_table.hpp"
#include "device_table_values_key.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

template <typename T, typename MakeValues>
inline
std::shared_ptr<const device_table> find_device_table(
	program_cache *cache,
	std::unique_ptr<const program_cache_key> key,
	int ordinal,
	MakeValues &&make_values
)
{
	REXLIB_ASSERT(key != nullptr);
	if (cache != nullptr)
	{
		if (const auto found = cache->touch(*key))
		{
			return std::static_pointer_cast<const device_table>(found);
		}
	}

	const auto values = std::forward<MakeValues>(make_values)();
	auto result = std::make_shared<device_table>(
		ordinal,
		values.data(),
		values.size() * sizeof(T)
	);
	if (cache != nullptr)
	{
		cache->store(std::move(key), result);
	}
	return result;
}

template <typename T>
inline
std::shared_ptr<const device_table> find_device_table(
	program_cache *cache,
	int ordinal,
	span<const T> values
)
{
	return find_device_table<T>(
		cache,
		std::make_unique<device_table_values_key>(
			ordinal,
			values.data(),
			values.size() * sizeof(T)
		),
		ordinal,
		[values] { return std::vector<T>(values.begin(), values.end()); }
	);
}

} // namespace cuda
} // namespace rexlib
