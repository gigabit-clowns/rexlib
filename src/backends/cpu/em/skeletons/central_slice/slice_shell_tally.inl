// SPDX-License-Identifier: GPL-3.0-only

#include "slice_shell_tally.hpp"

#include "slice_matching_operand_cores.hpp"

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/platform/assert.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
slice_shell_tally<T>::slice_shell_tally(
	const slice_matching_layout_plan &plan,
	std::size_t image_input
)
	: m_kernel(plan.get_slice_extent(), get_input_core(plan, image_input))
	, m_shell_count(plan.get_slice_extent() / 2 + 1)
{
	REXLIB_ASSERT(plan.get_output_count() == 2);
	REXLIB_ASSERT(plan.get_element_size() == 2 * m_shell_count);

	// The shifts of a run that add to one element are a group.
	const auto &layout = plan.get_shift_layout();
	const auto run_size = layout.compute_element_count();
	m_groups.reserve(run_size);
	joint_cursor cursor;
	for (std::size_t shift = 0; shift < run_size; ++shift)
	{
		layout.seek(cursor, shift);
		const auto element = cursor.get_offsets()[plan.get_element_operand()];
		const auto found = std::find(
			m_group_elements.begin(), m_group_elements.end(), element
		);
		m_groups.push_back(
			static_cast<std::size_t>(found - m_group_elements.begin())
		);
		if (found == m_group_elements.end())
		{
			m_group_elements.push_back(element);
		}
	}

	m_group_shifts.resize(m_group_elements.size());
	m_group_weights.resize(m_group_elements.size());
}

template <typename T>
inline
void slice_shell_tally<T>::add(
	const complex_type *slice,
	const complex_type *image,
	const T *transfer,
	const slice_match_weights<T> &weights,
	const shift_selection<T> &shifts,
	std::ptrdiff_t first_element,
	double *sums
)
{
	const auto selected = shifts.get_indices();
	const auto marks = shifts.get_marks();
	for (std::size_t group = 0; group < m_group_shifts.size(); ++group)
	{
		m_group_shifts[group].clear();
		m_group_weights[group].clear();
	}
	for (std::size_t i = 0; i < selected.size(); ++i)
	{
		const auto group = m_groups[selected[i]];
		m_group_shifts[group].push_back(selected[i]);
		m_group_weights[group].push_back(marks[i]);
	}

	const auto element_size = 2 * static_cast<std::ptrdiff_t>(m_shell_count);
	for (std::size_t group = 0; group < m_group_shifts.size(); ++group)
	{
		if (m_group_shifts[group].empty())
		{
			continue;
		}

		auto *cross =
			sums + (first_element + m_group_elements[group]) * element_size;
		m_kernel.correlate(
			slice,
			image,
			transfer,
			weights,
			shifts.get_phases(),
			make_span(m_group_shifts[group]),
			make_span(m_group_weights[group]),
			cross,
			cross + m_shell_count
		);
	}
}

} // namespace cpu
} // namespace rexlib
