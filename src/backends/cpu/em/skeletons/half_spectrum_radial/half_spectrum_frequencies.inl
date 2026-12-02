// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_frequencies.hpp"

namespace rexlib
{
namespace cpu
{

inline
half_spectrum_frequencies::half_spectrum_frequencies(
	std::size_t extent
) noexcept
	: m_extent(extent)
{
}

inline
std::size_t half_spectrum_frequencies::get_extent() const noexcept
{
	return m_extent;
}

inline
std::size_t half_spectrum_frequencies::get_shell_count() const noexcept
{
	return m_extent / 2 + 1;
}

inline
std::uint64_t half_spectrum_frequencies::square_frequency(
	std::size_t index
) const noexcept
{
	const auto first_negative = (m_extent + 1) / 2;
	const auto magnitude = static_cast<std::uint64_t>(
		index < first_negative ? index : m_extent - index
	);
	return magnitude * magnitude;
}

inline
std::uint64_t half_spectrum_frequencies::get_multiplicity(
	std::size_t column
) const noexcept
{
	const bool own_opposite = column == 0 || 2 * column == m_extent;
	return own_opposite ? 1 : 2;
}

} // namespace cpu
} // namespace rexlib
