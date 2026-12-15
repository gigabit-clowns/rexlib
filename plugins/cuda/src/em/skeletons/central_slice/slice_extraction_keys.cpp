// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_keys.hpp"

#include <boost/container_hash/hash.hpp>

namespace rexlib
{
namespace cuda
{

kaiser_bessel_table_key::kaiser_bessel_table_key(
	int ordinal,
	double half_width,
	double shape,
	numerical_type type
) noexcept
	: m_ordinal(ordinal)
	// -0 is held as +0.
	, m_half_width(half_width + 0.0)
	, m_shape(shape + 0.0)
	, m_type(type)
{
}

std::size_t kaiser_bessel_table_key::hash() const noexcept
{
	std::size_t seed = 0;
	boost::hash_combine(seed, m_ordinal);
	boost::hash_combine(seed, m_half_width);
	boost::hash_combine(seed, m_shape);
	boost::hash_combine(seed, static_cast<int>(m_type));
	return seed;
}

bool kaiser_bessel_table_key::equals(
	const program_cache_key &other
) const noexcept
{
	// The cache compares only keys of the same type.
	const auto &key = static_cast<const kaiser_bessel_table_key&>(other);
	return m_ordinal == key.m_ordinal &&
		m_half_width == key.m_half_width &&
		m_shape == key.m_shape &&
		m_type == key.m_type;
}

slice_volume_phases_key::slice_volume_phases_key(
	int ordinal,
	std::size_t extent
) noexcept
	: m_ordinal(ordinal)
	, m_extent(extent)
{
}

std::size_t slice_volume_phases_key::hash() const noexcept
{
	std::size_t seed = 0;
	boost::hash_combine(seed, m_ordinal);
	boost::hash_combine(seed, m_extent);
	return seed;
}

bool slice_volume_phases_key::equals(
	const program_cache_key &other
) const noexcept
{
	// The cache compares only keys of the same type.
	const auto &key = static_cast<const slice_volume_phases_key&>(other);
	return m_ordinal == key.m_ordinal && m_extent == key.m_extent;
}

} // namespace cuda
} // namespace rexlib
