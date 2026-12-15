// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_translation.hpp"

#include <cmath>
#include <limits>

namespace rexlib
{
namespace portable
{

namespace detail
{

/// Split -shift / extent, reduced to [-1/2, 1/2], at 2^-exponent.
template <typename T>
REXLIB_PORTABLE_FUNCTION inline
void split_turns(
	std::size_t extent,
	double shift,
	int exponent,
	T &high,
	T &low
) noexcept
{
	const auto n = static_cast<double>(extent);
	auto turns = -shift / n;
	// The residual of the division, so that -shift = (turns + correction) n.
	const auto correction = -std::fma(turns, n, shift) / n;
	turns -= std::rint(turns);
	const auto rounded =
		std::ldexp(std::rint(std::ldexp(turns, exponent)), -exponent);
	high = static_cast<T>(rounded);
	// The rest of turns below the grid of rounded, with the correction.
	low = static_cast<T>((turns - rounded) + correction);
}

} // namespace detail

template <typename Complex>
REXLIB_PORTABLE_FUNCTION inline
half_spectrum_translation<Complex>::half_spectrum_translation() noexcept
	: m_high_x(0)
	, m_low_x(0)
	, m_high_y(0)
	, m_low_y(0)
{
}

template <typename Complex>
REXLIB_PORTABLE_FUNCTION inline
half_spectrum_translation<Complex>::half_spectrum_translation(
	std::size_t extent,
	double shift_x,
	double shift_y
) noexcept
	: half_spectrum_translation()
{
	const auto exponent = get_split_exponent(extent);
	detail::split_turns(extent, shift_x, exponent, m_high_x, m_low_x);
	detail::split_turns(extent, shift_y, exponent, m_high_y, m_low_y);
}

template <typename Complex>
REXLIB_PORTABLE_FUNCTION inline
Complex half_spectrum_translation<Complex>::operator()(
	std::int32_t k_x,
	std::int32_t k_y
) const noexcept
{
	// 2 pi, the double nearest to it.
	const auto angle =
		static_cast<value_type>(6.283185307179586) * compute_turns(k_x, k_y);
	return Complex(std::cos(angle), std::sin(angle));
}

template <typename Complex>
REXLIB_PORTABLE_FUNCTION inline
typename half_spectrum_translation<Complex>::value_type
half_spectrum_translation<Complex>::compute_turns(
	std::int32_t k_x,
	std::int32_t k_y
) const noexcept
{
	auto turns =
		compute_axis_turns(k_x, m_high_x, m_low_x) +
		compute_axis_turns(k_y, m_high_y, m_low_y);
	turns -= std::rint(turns);
	return turns;
}

template <typename Complex>
REXLIB_PORTABLE_FUNCTION inline
int half_spectrum_translation<Complex>::get_split_exponent(
	std::size_t extent
) noexcept
{
	// The number of bits of the greatest |k|, n / 2.
	int bits = 0;
	for (auto k = extent / 2; k != 0; k >>= 1)
	{
		++bits;
	}
	return std::numeric_limits<value_type>::digits + 1 - bits;
}

template <typename Complex>
REXLIB_PORTABLE_FUNCTION inline
typename half_spectrum_translation<Complex>::value_type
half_spectrum_translation<Complex>::compute_axis_turns(
	std::int32_t k,
	value_type high,
	value_type low
) noexcept
{
	const auto frequency = static_cast<value_type>(k);
	// k high less its nearest whole number, then k low.
	auto turns = frequency * high;
	turns -= std::rint(turns);
	return turns + frequency * low;
}

} // namespace portable
} // namespace rexlib
