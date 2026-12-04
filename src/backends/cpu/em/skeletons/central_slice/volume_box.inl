// SPDX-License-Identifier: GPL-3.0-only

#include "volume_box.hpp"

#include <rexlib/core/platform/assert.hpp>

namespace rexlib
{
namespace cpu
{

inline
volume_box::volume_box(
	std::size_t extent,
	const frequency_interval &z,
	const frequency_interval &y,
	const frequency_interval &x
) noexcept
	: m_z(z)
	, m_y(y)
	, m_x(x)
	, m_z_offset(z.get_lower() < 0 ? static_cast<std::ptrdiff_t>(extent) : 0)
	, m_y_offset(y.get_lower() < 0 ? static_cast<std::ptrdiff_t>(extent) : 0)
	, m_x_offset(x.get_lower() < 0 ? static_cast<std::ptrdiff_t>(extent) : 0)
{
	REXLIB_ASSERT((z.get_lower() < 0) == (z.get_upper() < 0));
	REXLIB_ASSERT((y.get_lower() < 0) == (y.get_upper() < 0));
	REXLIB_ASSERT((x.get_lower() < 0) == (x.get_upper() < 0));
}

inline
tap_range volume_box::clip_x(
	std::ptrdiff_t first,
	std::ptrdiff_t count
) const noexcept
{
	return tap_range::clip(first, count, m_x.get_lower(), m_x.get_upper());
}

inline
tap_range volume_box::clip_y(
	std::ptrdiff_t first,
	std::ptrdiff_t count
) const noexcept
{
	return tap_range::clip(first, count, m_y.get_lower(), m_y.get_upper());
}

inline
tap_range volume_box::clip_z(
	std::ptrdiff_t first,
	std::ptrdiff_t count
) const noexcept
{
	return tap_range::clip(first, count, m_z.get_lower(), m_z.get_upper());
}

inline
std::ptrdiff_t volume_box::get_stored_x(
	std::ptrdiff_t frequency
) const noexcept
{
	return frequency + m_x_offset;
}

inline
std::ptrdiff_t volume_box::get_stored_y(
	std::ptrdiff_t frequency
) const noexcept
{
	return frequency + m_y_offset;
}

inline
std::ptrdiff_t volume_box::get_stored_z(
	std::ptrdiff_t frequency
) const noexcept
{
	return frequency + m_z_offset;
}

inline
frequency_bounds volume_box::get_reach(double margin) const noexcept
{
	return frequency_bounds(
		{{
			static_cast<double>(m_x.get_lower()),
			static_cast<double>(m_y.get_lower()),
			static_cast<double>(m_z.get_lower())
		}},
		{{
			static_cast<double>(m_x.get_upper()),
			static_cast<double>(m_y.get_upper()),
			static_cast<double>(m_z.get_upper())
		}}
	).widened(margin);
}

} // namespace cpu
} // namespace rexlib
