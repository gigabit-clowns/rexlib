// SPDX-License-Identifier: GPL-3.0-only

#include "slice_match_weights.hpp"

#include <backends/cpu/em/skeletons/central_slice/shell_weights.hpp>

#include <cstdint>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_match_weights<T>::slice_match_weights(std::size_t extent)
	: m_extent(extent)
	, m_disc(extent, -1)
	, m_weights(extent * (extent / 2 + 1))
{
}

template <typename T>
inline
void slice_match_weights<T>::set_radial_weights(
	const T *radial,
	std::ptrdiff_t radial_stride
)
{
	const auto shell_count = m_extent / 2 + 1;
	const auto last_shell = find_last_shell(radial, radial_stride, shell_count);
	m_disc = slice_disc(m_extent, last_shell);

	for (std::size_t row = 0; row < m_extent; ++row)
	{
		const auto count =
			static_cast<std::int32_t>(m_disc.get_column_count(row));
		auto *weights = m_weights.data() + row * shell_count;
		fill_shell_weights(
			radial,
			radial_stride,
			last_shell,
			m_disc.get_frequency(row),
			0,
			count,
			weights
		);
		for (std::int32_t column = 1; column < count; ++column)
		{
			weights[column] *= T(2);
		}
	}
}

template <typename T>
inline
const slice_disc& slice_match_weights<T>::get_disc() const noexcept
{
	return m_disc;
}

template <typename T>
inline
const T* slice_match_weights<T>::get_row(std::size_t row) const noexcept
{
	return m_weights.data() + row * (m_extent / 2 + 1);
}

} // namespace cpu
} // namespace rexlib
