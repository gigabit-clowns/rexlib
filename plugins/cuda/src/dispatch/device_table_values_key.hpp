// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_cache_key.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The key of a table by what it holds: the device and the bytes of
 * its values.
 *
 * For values a build derives on every call anyway, such as the offsets of
 * an insertion, the values are the one key that misses nothing they depend
 * on. Tables of the same bytes on the same device are interchangeable,
 * since a table is only read, whatever they were made for.
 */
class device_table_values_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Construct the key of some values on a device.
	 *
	 * @param ordinal The device.
	 * @param values The values. May be null when @p size is zero.
	 * @param size The size of the values, in bytes.
	 */
	device_table_values_key(int ordinal, const void *values, std::size_t size);

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
	std::vector<unsigned char> m_bytes;
	/// Kept, since the cache hashes a key on every lookup and store.
	std::size_t m_hash;
};

} // namespace cuda
} // namespace rexlib
