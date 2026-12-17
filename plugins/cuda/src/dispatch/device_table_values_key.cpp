// SPDX-License-Identifier: GPL-3.0-only

#include "device_table_values_key.hpp"

#include <boost/container_hash/hash.hpp>

namespace rexlib
{
namespace cuda
{

device_table_values_key::device_table_values_key(
	int ordinal,
	const void *values,
	std::size_t size
)
	: m_ordinal(ordinal)
	, m_bytes()
	, m_hash(0)
{
	const auto *bytes = static_cast<const unsigned char*>(values);
	if (size != 0)
	{
		m_bytes.assign(bytes, bytes + size);
	}
	boost::hash_combine(m_hash, m_ordinal);
	boost::hash_range(m_hash, m_bytes.begin(), m_bytes.end());
}

std::size_t device_table_values_key::hash() const noexcept
{
	return m_hash;
}

bool device_table_values_key::equals(
	const program_cache_key &other
) const noexcept
{
	// The cache compares only keys of the same type.
	const auto &key = static_cast<const device_table_values_key&>(other);
	return m_ordinal == key.m_ordinal && m_bytes == key.m_bytes;
}

} // namespace cuda
} // namespace rexlib
