// SPDX-License-Identifier: GPL-3.0-only

#include "slice_disc.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace rexlib
{
namespace cpu
{

slice_disc::slice_disc(std::size_t extent, std::ptrdiff_t last_shell)
	: m_extent(extent)
	, m_last_shell(last_shell)
	, m_column_counts(extent, 0)
{
	if (last_shell < 0)
	{
		return;
	}

	const auto n = static_cast<std::ptrdiff_t>(extent);
	const auto h = n / 2 + 1;

	// The columns and the rows of an even extent stop short of its Nyquist
	// frequency.
	const auto last_column = h - (n % 2 == 0 ? 2 : 1);
	const auto highest_row = n % 2 == 0 ? n / 2 - 1 : n / 2;
	const auto radius = static_cast<double>(last_shell) + 0.5;
	const auto widest =
		std::min(last_column, static_cast<std::ptrdiff_t>(radius));
	const auto farthest_row = std::min(highest_row, widest);

	for (std::size_t row = 0; row < extent; ++row)
	{
		const auto k_y = get_frequency(row);
		const auto k_y_value = static_cast<double>(k_y);
		const auto reach = radius * radius - k_y_value * k_y_value;
		if (std::abs(k_y) <= farthest_row && reach >= 0.0)
		{
			const auto last = std::min(
				widest,
				static_cast<std::ptrdiff_t>(std::sqrt(reach))
			);
			m_column_counts[row] = static_cast<std::int32_t>(last + 1);
		}
	}
}

std::size_t slice_disc::get_extent() const noexcept
{
	return m_extent;
}

std::ptrdiff_t slice_disc::get_last_shell() const noexcept
{
	return m_last_shell;
}

std::ptrdiff_t slice_disc::get_frequency(std::size_t row) const noexcept
{
	const auto stored_row = static_cast<std::ptrdiff_t>(row);
	const auto n = static_cast<std::ptrdiff_t>(m_extent);
	return stored_row < (n + 1) / 2 ? stored_row : stored_row - n;
}

std::ptrdiff_t slice_disc::get_column_count(std::size_t row) const noexcept
{
	return m_column_counts[row];
}

} // namespace cpu
} // namespace rexlib
