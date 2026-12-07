// SPDX-License-Identifier: GPL-3.0-only

#include "shift_selection.hpp"

#include <rexlib/core/layout/joint_cursor.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
shift_selection<T>::shift_selection(
	const joint_layout &layout,
	std::size_t slice_extent,
	std::size_t shift_operand,
	std::ptrdiff_t shift_stride,
	std::size_t mark_operand,
	T skipping_mark
)
	: m_operand_count(layout.get_number_of_operands())
	, m_shift_operand(shift_operand)
	, m_shift_stride(shift_stride)
	, m_mark_operand(mark_operand)
	, m_skipping_mark(skipping_mark)
	, m_phases(slice_extent)
	, m_has_phases(layout.compute_element_count())
	, m_run(nullptr)
{
	const auto run_size = m_has_phases.size();
	m_phases.resize(run_size);
	m_indices.reserve(run_size);
	m_marks.reserve(run_size);
	m_offsets.reserve(run_size * m_operand_count);

	joint_cursor cursor;
	for (std::size_t shift = 0; shift < run_size; ++shift)
	{
		layout.seek(cursor, shift);
		const auto offsets = cursor.get_offsets();
		m_offsets.insert(m_offsets.end(), offsets.begin(), offsets.end());
	}
}

template <typename T>
inline
void shift_selection<T>::select(const T *shifts, const T *marks)
{
	if (shifts != m_run)
	{
		m_run = shifts;
		std::fill(m_has_phases.begin(), m_has_phases.end(), 0);
	}

	m_indices.clear();
	m_marks.clear();
	for (std::size_t shift = 0; shift < m_has_phases.size(); ++shift)
	{
		const auto mark = marks[get_offset(shift, m_mark_operand)];
		if (mark == m_skipping_mark)
		{
			continue;
		}

		m_indices.push_back(shift);
		m_marks.push_back(mark);
		if (!m_has_phases[shift])
		{
			const auto *value = shifts + get_offset(shift, m_shift_operand);
			m_phases.set_shift(
				shift,
				static_cast<double>(value[0]),
				static_cast<double>(value[m_shift_stride])
			);
			m_has_phases[shift] = 1;
		}
	}
}

template <typename T>
inline
bool shift_selection<T>::selects_any(const T *marks) const noexcept
{
	for (std::size_t shift = 0; shift < m_has_phases.size(); ++shift)
	{
		if (marks[get_offset(shift, m_mark_operand)] != m_skipping_mark)
		{
			return true;
		}
	}
	return false;
}

template <typename T>
inline
std::size_t shift_selection<T>::get_run_size() const noexcept
{
	return m_has_phases.size();
}

template <typename T>
inline
span<const std::size_t> shift_selection<T>::get_indices() const noexcept
{
	return make_span(m_indices);
}

template <typename T>
inline
span<const T> shift_selection<T>::get_marks() const noexcept
{
	return make_span(m_marks);
}

template <typename T>
inline
std::ptrdiff_t shift_selection<T>::get_offset(
	std::size_t shift,
	std::size_t operand
) const noexcept
{
	return m_offsets[shift * m_operand_count + operand];
}

template <typename T>
inline
const shift_phases<T>& shift_selection<T>::get_phases() const noexcept
{
	return m_phases;
}

} // namespace cpu
} // namespace rexlib
