// SPDX-License-Identifier: GPL-3.0-only

#include "cufft_plan_key.hpp"

#include <boost/container_hash/hash.hpp>

namespace rexlib
{
namespace cuda
{

cufft_plan_key::cufft_plan_key(
	int ordinal,
	numerical_type complex_type,
	const fourier_transform_geometry &geometry
) noexcept
	: m_ordinal(ordinal)
	, m_complex_type(complex_type)
	, m_geometry(geometry)
{
}

std::size_t cufft_plan_key::hash() const noexcept
{
	std::size_t seed = m_geometry.hash();
	boost::hash_combine(seed, m_ordinal);
	boost::hash_combine(seed, static_cast<int>(m_complex_type));
	return seed;
}

bool cufft_plan_key::equals(const program_cache_key &other) const noexcept
{
	// The cache compares only keys of the same type.
	const auto &key = static_cast<const cufft_plan_key&>(other);
	return m_ordinal == key.m_ordinal &&
		m_complex_type == key.m_complex_type &&
		m_geometry == key.m_geometry;
}

} // namespace cuda
} // namespace rexlib
