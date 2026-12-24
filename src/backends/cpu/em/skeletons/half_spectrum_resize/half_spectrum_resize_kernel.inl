// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_resize_kernel.hpp"

#include <backends/cpu/loops/parallel_grain.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_resize.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/platform/assert.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Element>
inline
half_spectrum_resize_kernel<Element>::half_spectrum_resize_kernel(
	const operand_core &resized_core,
	const operand_core &spectrum_core
) noexcept
	: half_spectrum_resize_kernel(
		resized_core,
		spectrum_core,
		resized_core.get_rank() - 2
	)
{
}

// An image is read as a volume of one plane, whose frequency is 0.
template <typename Element>
inline
half_spectrum_resize_kernel<Element>::half_spectrum_resize_kernel(
	const operand_core &resized_core,
	const operand_core &spectrum_core,
	std::size_t row_axis
) noexcept
	: m_resized_extent(resized_core.get_extent(row_axis))
	, m_spectrum_extent(spectrum_core.get_extent(row_axis))
	, m_resized_plane_count(row_axis > 0 ? m_resized_extent : 1)
	, m_spectrum_plane_count(row_axis > 0 ? m_spectrum_extent : 1)
	, m_column_count(resized_core.get_extent(row_axis + 1))
	, m_copied_count(
		portable::get_resized_column_count(
			m_resized_extent,
			m_spectrum_extent
		)
	)
	, m_resized_plane_stride(row_axis > 0 ? resized_core.get_stride(0) : 0)
	, m_resized_row_stride(resized_core.get_stride(row_axis))
	, m_resized_column_stride(resized_core.get_stride(row_axis + 1))
	, m_spectrum_plane_stride(row_axis > 0 ? spectrum_core.get_stride(0) : 0)
	, m_spectrum_row_stride(spectrum_core.get_stride(row_axis))
	, m_spectrum_column_stride(spectrum_core.get_stride(row_axis + 1))
{
	REXLIB_ASSERT( row_axis <= 1 );
}

template <typename Element>
inline
void half_spectrum_resize_kernel<Element>::operator()(
	const batched_core_layout_plan& /*plan*/,
	const loop_schedule &inner,
	Element *resized,
	const Element *spectrum
) const
{
	inner.with_grain(grain_for_cost(m_column_count)).run(
		get_inner_count(),
		[this, resized, spectrum] (std::size_t begin, std::size_t end)
		{
			resize_rows(begin, end, resized, spectrum);
		}
	);
}

template <typename Element>
inline
std::size_t
half_spectrum_resize_kernel<Element>::get_element_cost() const noexcept
{
	return get_inner_count() * m_column_count;
}

template <typename Element>
inline
std::size_t
half_spectrum_resize_kernel<Element>::get_inner_count() const noexcept
{
	return m_resized_plane_count * m_resized_extent;
}

template <typename Element>
inline
void half_spectrum_resize_kernel<Element>::resize_rows(
	std::size_t begin,
	std::size_t end,
	Element *resized,
	const Element *spectrum
) const noexcept
{
	const auto find_source = [] (
		std::size_t position,
		std::size_t resized_count,
		std::size_t spectrum_count
	)
	{
		return portable::get_resized_source_row(
			static_cast<std::ptrdiff_t>(position),
			static_cast<std::ptrdiff_t>(resized_count),
			static_cast<std::ptrdiff_t>(spectrum_count)
		);
	};

	for (auto i = begin; i < end; ++i)
	{
		const auto plane = i / m_resized_extent;
		const auto row = i % m_resized_extent;
		const auto source_plane =
			find_source(plane, m_resized_plane_count, m_spectrum_plane_count);
		const auto source_row =
			find_source(row, m_resized_extent, m_spectrum_extent);
		const auto is_held = source_plane >= 0 && source_row >= 0;

		Element *to =
			resized +
			static_cast<std::ptrdiff_t>(plane) * m_resized_plane_stride +
			static_cast<std::ptrdiff_t>(row) * m_resized_row_stride;
		if (is_held)
		{
			copy_columns(
				to,
				spectrum +
					source_plane * m_spectrum_plane_stride +
					source_row * m_spectrum_row_stride
			);
		}
		clear_columns(to, is_held ? m_copied_count : 0);
	}
}

template <typename Element>
inline
void half_spectrum_resize_kernel<Element>::copy_columns(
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
void half_spectrum_resize_kernel<Element>::clear_columns(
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
