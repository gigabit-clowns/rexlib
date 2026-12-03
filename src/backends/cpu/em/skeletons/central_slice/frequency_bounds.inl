// SPDX-License-Identifier: GPL-3.0-only

#include "frequency_bounds.hpp"

namespace rexlib
{
namespace cpu
{

inline
frequency_bounds::frequency_bounds(
	const volume_frequency &lower,
	const volume_frequency &upper
) noexcept
	: m_lower(lower)
	, m_upper(upper)
{
}

inline
double frequency_bounds::get_lower(std::size_t axis) const noexcept
{
	return m_lower[axis];
}

inline
double frequency_bounds::get_upper(std::size_t axis) const noexcept
{
	return m_upper[axis];
}

inline
frequency_bounds frequency_bounds::widened(double margin) const noexcept
{
	return frequency_bounds(
		{{ m_lower[0] - margin, m_lower[1] - margin, m_lower[2] - margin }},
		{{ m_upper[0] + margin, m_upper[1] + margin, m_upper[2] + margin }}
	);
}

inline
bool frequency_bounds::overlaps(const volume_frequency &span) const noexcept
{
	return
		m_lower[0] <= span[0] && -span[0] <= m_upper[0] &&
		m_lower[1] <= span[1] && -span[1] <= m_upper[1] &&
		m_lower[2] <= span[2] && -span[2] <= m_upper[2];
}

} // namespace cpu
} // namespace rexlib
