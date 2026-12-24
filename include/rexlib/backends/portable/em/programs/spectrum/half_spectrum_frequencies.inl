// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_frequencies.hpp"

#include "../../../numerical/floor_square_root.hpp"
#include "../../../numerical/rounded_square_root.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
half_spectrum_frequencies::half_spectrum_frequencies(
	std::size_t extent
) noexcept
	: m_extent(extent)
{
}

REXLIB_PORTABLE_FUNCTION inline
std::size_t half_spectrum_frequencies::get_extent() const noexcept
{
	return m_extent;
}

REXLIB_PORTABLE_FUNCTION inline
std::size_t half_spectrum_frequencies::get_shell_count() const noexcept
{
	return m_extent / 2 + 1;
}

REXLIB_PORTABLE_FUNCTION inline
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

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t half_spectrum_frequencies::get_multiplicity(
	std::size_t column
) const noexcept
{
	const bool own_opposite = column == 0 || 2 * column == m_extent;
	return own_opposite ? 1 : 2;
}

REXLIB_PORTABLE_FUNCTION inline
half_spectrum_column_run half_spectrum_frequencies::get_shell_columns(
	std::uint64_t shell,
	std::uint64_t leading_squared_radius
) const noexcept
{
	// The shell s holds the squared radii from s (s - 1) + 1 to s (s + 1),
	// and the shell 0 the radius 0 alone.
	const auto lowest = shell == 0 ? 0 : shell * (shell - 1) + 1;
	const auto highest = shell * (shell + 1);
	const auto column_count = static_cast<std::uint64_t>(get_shell_count());
	if (highest < leading_squared_radius)
	{
		return half_spectrum_column_run{0, 0};
	}

	const auto first = lowest <= leading_squared_radius
		? 0
		: floor_square_root(lowest - leading_squared_radius - 1) + 1;
	const auto last = floor_square_root(highest - leading_squared_radius);
	const auto end = last < column_count ? last + 1 : column_count;
	return half_spectrum_column_run{first < end ? first : end, end};
}

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t half_spectrum_frequencies::count_frequencies(
	const half_spectrum_column_run &run
) const noexcept
{
	if (run.first >= run.end)
	{
		return 0;
	}

	// Two per column, less one for each end of the last axis in the run
	// that is its own opposite.
	auto count = 2 * (run.end - run.first);
	count -= run.first == 0 ? 1 : 0;
	count -= 2 * (run.end - 1) == m_extent ? 1 : 0;
	return count;
}

REXLIB_PORTABLE_FUNCTION inline
half_spectrum_slabs::half_spectrum_slabs(std::uint64_t row_count) noexcept
	: m_row_count(row_count)
	, m_rows_per_slab(rounded_square_root(row_count))
{
	if (m_rows_per_slab == 0)
	{
		m_rows_per_slab = 1;
	}
}

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t half_spectrum_slabs::get_rows_per_slab() const noexcept
{
	return m_rows_per_slab;
}

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t half_spectrum_slabs::get_slab_count() const noexcept
{
	return (m_row_count + m_rows_per_slab - 1) / m_rows_per_slab;
}

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t half_spectrum_slabs::get_first_row(
	std::uint64_t slab
) const noexcept
{
	return slab * m_rows_per_slab;
}

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t half_spectrum_slabs::get_end_row(
	std::uint64_t slab
) const noexcept
{
	const auto end = (slab + 1) * m_rows_per_slab;
	return end < m_row_count ? end : m_row_count;
}

} // namespace portable
} // namespace rexlib
