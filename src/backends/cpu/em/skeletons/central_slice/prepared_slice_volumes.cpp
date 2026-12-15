// SPDX-License-Identifier: GPL-3.0-only

#include "prepared_slice_volumes.hpp"

#include <boost/container_hash/hash.hpp>

#include <atomic>

namespace rexlib
{
namespace cpu
{

namespace
{

std::atomic<std::size_t>& get_total_fills() noexcept
{
	static std::atomic<std::size_t> fills(0);
	return fills;
}

} // anonymous namespace

std::size_t get_total_slice_volume_fill_count() noexcept
{
	return get_total_fills().load();
}

void count_slice_volume_fill() noexcept
{
	++get_total_fills();
}

prepared_slice_volumes_key::prepared_slice_volumes_key(
	numerical_type type
) noexcept
	: m_type(type)
{
}

std::size_t prepared_slice_volumes_key::hash() const noexcept
{
	std::size_t seed = 0;
	boost::hash_combine(seed, static_cast<int>(m_type));
	return seed;
}

bool prepared_slice_volumes_key::equals(
	const program_cache_key &other
) const noexcept
{
	// The cache compares only keys of the same type.
	return m_type ==
		static_cast<const prepared_slice_volumes_key&>(other).m_type;
}

} // namespace cpu
} // namespace rexlib
