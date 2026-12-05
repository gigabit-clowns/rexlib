// SPDX-License-Identifier: GPL-3.0-only

#include "slice_image_matcher.hpp"

#include <limits>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Transfer>
inline
slice_image_matcher<T, Transfer>::slice_image_matcher(
	const slice_matching_layout_plan &plan,
	const table_type &table
)
	: m_plan(&plan)
	, m_reader(table)
	, m_kernel(
		plan.get_slice_extent(),
		plan.get_input_core(slice_matching_layout_plan::image_input)
	)
	, m_weights(plan.get_slice_extent())
	, m_shifts(
		plan.get_shift_layout(),
		plan.get_slice_extent(),
		slice_matching_layout_plan::shift_input,
		plan.get_input_core(slice_matching_layout_plan::shift_input)
			.get_stride(0),
		slice_matching_layout_plan::score_input,
		-std::numeric_limits<T>::infinity()
	)
	, m_cross(m_shifts.get_run_size())
	, m_radial(nullptr)
{
}

template <typename T, typename Transfer>
template <typename... Ins>
inline
void slice_image_matcher<T, Transfer>::match(
	const complex_type *slice,
	span<const std::ptrdiff_t> slice_offsets,
	std::size_t image,
	const std::tuple<const Ins*...> &inputs,
	double *sums
)
{
	using plan_type = slice_matching_layout_plan;

	m_plan->get_image_layout().seek(m_cursor, image);
	const auto image_offsets = m_cursor.get_offsets();
	const auto offset_of = [&] (std::size_t operand)
	{
		return slice_offsets[operand] + image_offsets[operand];
	};

	m_shifts.select(
		std::get<plan_type::shift_input>(inputs) +
			offset_of(plan_type::shift_input),
		std::get<plan_type::score_input>(inputs) +
			offset_of(plan_type::score_input)
	);
	const auto shifts = m_shifts.get_indices();
	if (shifts.empty())
	{
		return;
	}

	const auto *radial =
		std::get<Transfer::radial_index>(inputs) +
		offset_of(Transfer::radial_index);
	if (radial != m_radial)
	{
		m_radial = radial;
		m_weights.set_radial_weights(
			radial,
			m_plan->get_input_core(Transfer::radial_index).get_stride(0)
		);
	}

	const auto *transfer = m_reader.read(
		std::get<Transfer::parameter_index>(inputs) +
			offset_of(Transfer::parameter_index),
		static_cast<std::size_t>(
			offset_of(m_plan->get_index_operand(Transfer::parameter_index))
		)
	);
	const auto power = m_kernel.match(
		slice,
		std::get<plan_type::image_input>(inputs) +
			offset_of(plan_type::image_input),
		transfer,
		m_weights,
		m_shifts.get_phases(),
		shifts,
		m_cross.data()
	);
	const auto element_operand = m_plan->get_element_operand();
	const auto first_element = image_offsets[element_operand];
	for (std::size_t i = 0; i < shifts.size(); ++i)
	{
		const auto element =
			first_element + m_shifts.get_offset(shifts[i], element_operand);
		sums[element] += 2.0 * m_cross[i] - power;
	}
}

} // namespace cpu
} // namespace rexlib
