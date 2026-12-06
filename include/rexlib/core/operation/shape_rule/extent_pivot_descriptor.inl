// SPDX-License-Identifier: GPL-3.0-only

#include "extent_pivot_descriptor.hpp"

namespace rexlib
{

inline
extent_pivot_descriptor::extent_pivot_descriptor(
	extent_pivot_source source,
	const extent_domain &domain,
	std::size_t upper_bound
) noexcept
	: m_source(source)
	, m_domain(domain)
	, m_upper_bound(upper_bound)
{
}

inline
extent_pivot_source extent_pivot_descriptor::get_source() const noexcept
{
	return m_source;
}

inline
const extent_domain& extent_pivot_descriptor::get_domain() const noexcept
{
	return m_domain;
}

inline
bool extent_pivot_descriptor::has_upper_bound() const noexcept
{
	return m_upper_bound != no_extent_bound;
}

inline
std::size_t extent_pivot_descriptor::get_upper_bound() const noexcept
{
	return m_upper_bound;
}

} // namespace rexlib
