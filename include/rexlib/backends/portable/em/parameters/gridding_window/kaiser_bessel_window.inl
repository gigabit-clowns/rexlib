// SPDX-License-Identifier: GPL-3.0-only

#include "kaiser_bessel_window.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
kaiser_bessel_window<T>::kaiser_bessel_window(
	const T *table,
	std::int32_t step_count,
	T scale,
	T half_width,
	std::int32_t tap_count
) noexcept
	: m_table(table)
	, m_step_count(step_count)
	, m_scale(scale)
	, m_half_width(half_width)
	, m_tap_count(tap_count)
{
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::int32_t kaiser_bessel_window<T>::get_tap_count() const noexcept
{
	return m_tap_count;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T kaiser_bessel_window<T>::get_half_width() const noexcept
{
	return m_half_width;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::int32_t kaiser_bessel_window<T>::get_first_voxel(
	T coordinate
) const noexcept
{
	// floor(c - w) + 1, the floor taken by truncation and corrected below 0.
	const auto low = coordinate - m_half_width;
	const auto truncated = static_cast<std::int32_t>(low);
	return truncated - (low < static_cast<T>(truncated) ? 1 : 0) + 1;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T kaiser_bessel_window<T>::get_weight(
	std::int32_t first,
	std::int32_t tap,
	T coordinate
) const noexcept
{
	return evaluate(static_cast<T>(first + tap) - coordinate);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T kaiser_bessel_window<T>::evaluate(T distance) const noexcept
{
	using std::abs;

	// A position at or past the step count, which is |d| >= w, or not a
	// number, reads the two zeros past the end of the table: an integer
	// select rather than a floating point one. The position is held to the
	// step count before it is converted, which leaves every other position
	// as it is.
	const auto position = abs(distance) * m_scale;
	const auto last = static_cast<T>(m_step_count);
	const auto held = position < last ? position : last;
	const auto step = static_cast<std::int32_t>(held);
	const auto index = step < m_step_count ? step : m_step_count + 1;
	const auto fraction = held - static_cast<T>(index);
	const auto below = m_table[index];
	return below + fraction * (m_table[index + 1] - below);
}

} // namespace portable
} // namespace rexlib
