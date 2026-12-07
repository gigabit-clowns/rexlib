// SPDX-License-Identifier: GPL-3.0-only

#include "slice_shell_map.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>

#include <numeric>

namespace rexlib
{
namespace cpu
{

slice_shell_map::slice_shell_map(std::size_t extent)
	: m_extent(extent)
	, m_shells(extent * (extent / 2 + 1))
{
	const auto column_count = extent / 2 + 1;

	// No shell of a half spectrum of extent n exceeds n. The weight of a
	// shell is the shell itself.
	std::vector<std::int32_t> shells(extent + 1);
	std::iota(shells.begin(), shells.end(), 0);

	const slice_disc rows(extent, -1);
	for (std::size_t row = 0; row < extent; ++row)
	{
		fill_shell_weights(
			shells.data(),
			1,
			static_cast<std::ptrdiff_t>(extent),
			rows.get_frequency(row),
			0,
			static_cast<std::int32_t>(column_count),
			m_shells.data() + row * column_count
		);
	}
}

std::size_t slice_shell_map::get_extent() const noexcept
{
	return m_extent;
}

const std::int32_t* slice_shell_map::get_row(std::size_t row) const noexcept
{
	return m_shells.data() + row * (m_extent / 2 + 1);
}

} // namespace cpu
} // namespace rexlib
