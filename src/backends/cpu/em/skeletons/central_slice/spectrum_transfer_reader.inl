// SPDX-License-Identifier: GPL-3.0-only

#include "spectrum_transfer_reader.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
spectrum_transfer_reader<T>::spectrum_transfer_reader(
	const spectrum_transfer_table &table
)
	: m_table(&table)
	, m_image(
		table.is_contiguous()
			? 0
			: table.get_core().get_extent(0) * table.get_core().get_extent(1)
	)
	, m_holds_image(false)
	, m_index(0)
{
}

template <typename T>
inline
const T* spectrum_transfer_reader<T>::read(
	const T *weights,
	std::size_t index
)
{
	if (m_table->is_contiguous())
	{
		return weights;
	}

	if (!m_holds_image || m_index != index)
	{
		copy(weights);
		m_holds_image = true;
		m_index = index;
	}
	return m_image.data();
}

template <typename T>
inline
void spectrum_transfer_reader<T>::copy(const T *weights) noexcept
{
	const auto &core = m_table->get_core();
	const auto &disc = m_table->get_disc();
	const auto column_count = core.get_extent(1);
	for (std::size_t row = 0; row < core.get_extent(0); ++row)
	{
		const auto *from =
			weights + static_cast<std::ptrdiff_t>(row) * core.get_stride(0);
		T *to = m_image.data() + row * column_count;
		const auto count = disc.get_column_count(row);
		for (std::ptrdiff_t column = 0; column < count; ++column)
		{
			to[column] = from[column * core.get_stride(1)];
		}
	}
}

} // namespace cpu
} // namespace rexlib
