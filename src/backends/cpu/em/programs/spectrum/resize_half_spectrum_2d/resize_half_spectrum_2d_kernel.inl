// SPDX-License-Identifier: GPL-3.0-only

#include "resize_half_spectrum_2d_kernel.hpp"

#include <backends/cpu/loops/parallel_grain.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename Element>
inline
resize_half_spectrum_2d_kernel<Element>::resize_half_spectrum_2d_kernel(
	const operand_core &resized_core,
	const operand_core &spectrum_core
) noexcept
	: m_resized_extent(resized_core.get_extent(0))
	, m_spectrum_extent(spectrum_core.get_extent(0))
	, m_column_count(resized_core.get_extent(1))
	, m_copied_count(
		std::min(resized_core.get_extent(1), spectrum_core.get_extent(1))
	)
	, m_resized_row_stride(resized_core.get_stride(0))
	, m_resized_column_stride(resized_core.get_stride(1))
	, m_spectrum_row_stride(spectrum_core.get_stride(0))
	, m_spectrum_column_stride(spectrum_core.get_stride(1))
{
}

template <typename Element>
inline
void resize_half_spectrum_2d_kernel<Element>::operator()(
	const batched_core_layout_plan& /*plan*/,
	const loop_schedule &inner,
	Element *resized,
	const Element *spectrum
) const
{
	inner.with_grain(grain_for_cost(m_column_count)).run(
		m_resized_extent,
		[this, resized, spectrum] (std::size_t begin, std::size_t end)
		{
			resize_rows(begin, end, resized, spectrum);
		}
	);
}

template <typename Element>
inline
std::size_t
resize_half_spectrum_2d_kernel<Element>::get_element_cost() const noexcept
{
	return m_resized_extent * m_column_count;
}

template <typename Element>
inline
std::size_t
resize_half_spectrum_2d_kernel<Element>::get_inner_count() const noexcept
{
	return m_resized_extent;
}

template <typename Element>
inline
void resize_half_spectrum_2d_kernel<Element>::resize_rows(
	std::size_t begin,
	std::size_t end,
	Element *resized,
	const Element *spectrum
) const noexcept
{
	const auto first_negative_row = (m_resized_extent + 1) / 2;
	for (auto row = begin; row < end; ++row)
	{
		// The distance of the frequency of the row from 0.
		const auto is_negative = row >= first_negative_row;
		const auto distance = is_negative ? m_resized_extent - row : row;
		const auto is_held = is_negative
			? distance <= m_spectrum_extent / 2
			: distance < (m_spectrum_extent + 1) / 2;

		Element *to =
			resized + static_cast<std::ptrdiff_t>(row) * m_resized_row_stride;
		if (is_held)
		{
			const auto source_row =
				is_negative ? m_spectrum_extent - distance : distance;
			copy_columns(
				to,
				spectrum +
					static_cast<std::ptrdiff_t>(source_row) *
					m_spectrum_row_stride
			);
		}
		clear_columns(to, is_held ? m_copied_count : 0);
	}
}

template <typename Element>
inline
void resize_half_spectrum_2d_kernel<Element>::copy_columns(
	Element *to,
	const Element *from
) const noexcept
{
	if (m_resized_column_stride == 1 && m_spectrum_column_stride == 1)
	{
		for (std::size_t column = 0; column < m_copied_count; ++column)
		{
			to[column] = from[column];
		}
		return;
	}

	for (std::size_t column = 0; column < m_copied_count; ++column)
	{
		const auto position = static_cast<std::ptrdiff_t>(column);
		to[position * m_resized_column_stride] =
			from[position * m_spectrum_column_stride];
	}
}

template <typename Element>
inline
void resize_half_spectrum_2d_kernel<Element>::clear_columns(
	Element *to,
	std::size_t begin
) const noexcept
{
	if (m_resized_column_stride == 1)
	{
		for (auto column = begin; column < m_column_count; ++column)
		{
			to[column] = Element();
		}
		return;
	}

	for (auto column = begin; column < m_column_count; ++column)
	{
		to[static_cast<std::ptrdiff_t>(column) * m_resized_column_stride] =
			Element();
	}
}

} // namespace cpu
} // namespace rexlib
