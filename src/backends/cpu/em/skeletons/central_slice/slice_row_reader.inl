// SPDX-License-Identifier: GPL-3.0-only

#include "slice_row_reader.hpp"

#include <rexlib/core/platform/assert.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_row_reader<T>::slice_row_reader(const operand_core &image_core)
	: m_row_stride(image_core.get_stride(0))
	, m_column_stride(image_core.get_stride(1))
	, m_row(image_core.get_extent(1))
{
}

template <typename T>
inline
const typename slice_row_reader<T>::complex_type* slice_row_reader<T>::read(
	const complex_type *image,
	std::size_t row,
	std::size_t count
)
{
	REXLIB_ASSERT(count <= m_row.size());

	const auto *samples =
		image + static_cast<std::ptrdiff_t>(row) * m_row_stride;
	if (m_column_stride == 1)
	{
		return samples;
	}

	for (std::size_t column = 0; column < count; ++column)
	{
		m_row[column] =
			samples[static_cast<std::ptrdiff_t>(column) * m_column_stride];
	}
	return m_row.data();
}

} // namespace cpu
} // namespace rexlib
