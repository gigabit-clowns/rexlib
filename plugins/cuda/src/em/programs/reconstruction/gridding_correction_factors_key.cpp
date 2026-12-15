// SPDX-License-Identifier: GPL-3.0-only

#include "gridding_correction_factors_key.hpp"

#include <boost/container_hash/hash.hpp>

namespace rexlib
{
namespace cuda
{

gridding_correction_factors_key::gridding_correction_factors_key(
	int ordinal,
	const em::gridding_window &window,
	std::size_t grid_extent,
	std::size_t extent
) noexcept
	: m_ordinal(ordinal)
	, m_profile(window.get_profile())
	// -0 is held as +0.
	, m_half_width(window.get_half_width() + 0.0)
	, m_shape(window.get_shape() + 0.0)
	, m_grid_extent(grid_extent)
	, m_extent(extent)
{
}

std::size_t gridding_correction_factors_key::hash() const noexcept
{
	std::size_t seed = 0;
	boost::hash_combine(seed, m_ordinal);
	boost::hash_combine(seed, static_cast<int>(m_profile));
	boost::hash_combine(seed, m_half_width);
	boost::hash_combine(seed, m_shape);
	boost::hash_combine(seed, m_grid_extent);
	boost::hash_combine(seed, m_extent);
	return seed;
}

bool gridding_correction_factors_key::equals(
	const program_cache_key &other
) const noexcept
{
	// The cache compares only keys of the same type.
	const auto &key =
		static_cast<const gridding_correction_factors_key&>(other);
	return m_ordinal == key.m_ordinal &&
		m_profile == key.m_profile &&
		m_half_width == key.m_half_width &&
		m_shape == key.m_shape &&
		m_grid_extent == key.m_grid_extent &&
		m_extent == key.m_extent;
}

} // namespace cuda
} // namespace rexlib
