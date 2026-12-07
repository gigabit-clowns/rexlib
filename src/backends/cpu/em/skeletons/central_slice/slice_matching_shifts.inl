// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_shifts.hpp"

#include <algorithm>
#include <limits>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_matching_shifts<T>::slice_matching_shifts(
	const slice_matching_layout_plan &plan
)
	: m_plan(&plan)
	, m_phases(plan.get_slice_extent())
	, m_has_phases(plan.get_shift_layout().compute_element_count())
	, m_run(nullptr)
{
	m_phases.resize(m_has_phases.size());
	m_indices.reserve(m_has_phases.size());
	m_elements.reserve(m_has_phases.size());
}

template <typename T>
inline
void slice_matching_shifts<T>::select(
	const T *shifts,
	const T *scores,
	std::ptrdiff_t first_element
)
{
	using plan_type = slice_matching_layout_plan;

	if (shifts != m_run)
	{
		m_run = shifts;
		std::fill(m_has_phases.begin(), m_has_phases.end(), 0);
	}

	const auto &layout = m_plan->get_shift_layout();
	const auto shift_stride =
		m_plan->get_input_core(plan_type::shift_input).get_stride(0);
	const auto element_operand = m_plan->get_element_operand();
	m_indices.clear();
	m_elements.clear();
	for (std::size_t shift = 0; shift < m_has_phases.size(); ++shift)
	{
		layout.seek(m_cursor, shift);
		const auto offsets = m_cursor.get_offsets();
		const auto score = scores[offsets[plan_type::score_input]];
		if (score == -std::numeric_limits<T>::infinity())
		{
			continue;
		}

		m_indices.push_back(shift);
		m_elements.push_back(
			static_cast<std::size_t>(first_element + offsets[element_operand])
		);
		if (!m_has_phases[shift])
		{
			const auto *value = shifts + offsets[plan_type::shift_input];
			m_phases.set_shift(
				shift,
				static_cast<double>(value[0]),
				static_cast<double>(value[shift_stride])
			);
			m_has_phases[shift] = 1;
		}
	}
}

template <typename T>
inline
std::size_t slice_matching_shifts<T>::get_run_size() const noexcept
{
	return m_has_phases.size();
}

template <typename T>
inline
span<const std::size_t>
slice_matching_shifts<T>::get_indices() const noexcept
{
	return make_span(m_indices);
}

template <typename T>
inline
span<const std::size_t>
slice_matching_shifts<T>::get_elements() const noexcept
{
	return make_span(m_elements);
}

template <typename T>
inline
const shift_phases<T>& slice_matching_shifts<T>::get_phases() const noexcept
{
	return m_phases;
}

} // namespace cpu
} // namespace rexlib
