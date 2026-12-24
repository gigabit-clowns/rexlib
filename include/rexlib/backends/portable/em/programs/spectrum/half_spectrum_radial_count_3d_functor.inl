// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_count_3d_functor.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
half_spectrum_radial_count_3d_functor<T>::half_spectrum_radial_count_3d_functor(
	std::size_t extent
) noexcept
	: m_frequencies(extent)
{
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T half_spectrum_radial_count_3d_functor<T>::operator()(
	std::size_t shell
) const noexcept
{
	std::uint64_t count = 0;
	for (std::size_t z = 0; z <= shell; ++z)
	{
		std::uint64_t plane_count = 0;
		for (std::size_t y = 0; y <= shell; ++y)
		{
			const auto columns = m_frequencies.get_shell_columns(
				shell,
				static_cast<std::uint64_t>(z) * z +
					static_cast<std::uint64_t>(y) * y
			);
			if (columns.first >= columns.end)
			{
				// The shell does not reach this row nor those after it.
				break;
			}

			plane_count += m_frequencies.get_multiplicity(y) *
				m_frequencies.count_frequencies(columns);
		}
		count += m_frequencies.get_multiplicity(z) * plane_count;
	}

	return static_cast<T>(count);
}

} // namespace portable
} // namespace rexlib
