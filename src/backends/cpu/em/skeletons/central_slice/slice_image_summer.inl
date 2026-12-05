// SPDX-License-Identifier: GPL-3.0-only

#include "slice_image_summer.hpp"

#include "make_slice_state.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T, typename SampleWeight>
inline
slice_image_summer<T, SampleWeight>::slice_image_summer(
	const slice_insertion_layout_plan &plan,
	const parameters_type &parameters
)
	: m_plan(&plan)
	, m_parameters(parameters)
	, m_kernel(
		plan.get_slice_extent(),
		plan.get_input_core(2),
		plan.get_input_core(SampleWeight::radial_index)
	)
	, m_phases(plan.get_slice_extent())
	, m_shifts({{ 0 }})
	, m_weights({{ T(1) }})
{
	m_phases.resize(1);
	m_phases.set_shift(0, 0.0, 0.0);
}

template <typename T, typename SampleWeight>
template <typename... Ins>
inline
void slice_image_summer<T, SampleWeight>::sum(
	span<const std::ptrdiff_t> slice_offsets,
	const std::tuple<const Ins*...> &inputs,
	summed_slice<T> &sum
)
{
	const auto input_count = sizeof...(Ins);
	const auto &image_layout = m_plan->get_image_layout();
	const auto &shift_layout = m_plan->get_shift_layout();
	const auto image_count = m_plan->get_image_count();
	const auto shift_count = m_plan->get_shift_count();
	const auto *images = std::get<2>(inputs);
	const auto *radials = std::get<SampleWeight::radial_index>(inputs);

	sum.clear();
	m_offsets.resize(input_count);
	for (std::size_t image = 0; image < image_count; ++image)
	{
		image_layout.seek(m_image_cursor, image);
		const auto image_offsets = m_image_cursor.get_offsets();
		for (std::size_t shift = 0; shift < shift_count; ++shift)
		{
			shift_layout.seek(m_shift_cursor, shift);
			const auto shift_offsets = m_shift_cursor.get_offsets();
			for (std::size_t input = 0; input < input_count; ++input)
			{
				m_offsets[input] = slice_offsets[input] +
					image_offsets[input] + shift_offsets[input];
			}

			const auto state = make_slice_state<T, SampleWeight>(
				m_parameters,
				*m_plan,
				inputs,
				make_span(m_offsets)
			);
			m_kernel.add(
				images + m_offsets[2],
				state,
				radials + m_offsets[SampleWeight::radial_index],
				m_phases,
				make_span(m_shifts),
				make_span(m_weights),
				sum
			);
		}
	}
}

} // namespace cpu
} // namespace rexlib
