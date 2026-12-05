// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_task.hpp"

#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/span.hpp>

#include <algorithm>
#include <limits>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Transfer>
inline
slice_matching_task<T, Transfer>::slice_matching_task(
	const slice_matching_layout_plan &plan,
	const slice_extractor<T> &extractor,
	const slice_disc &disc,
	const table_type &table
)
	: m_plan(&plan)
	, m_extractor(&extractor)
	, m_disc(disc)
	, m_reader(table)
	, m_kernel(
		plan.get_slice_extent(),
		plan.get_input_core(slice_matching_layout_plan::image_input)
	)
	, m_weights(plan.get_slice_extent())
	, m_phases(plan.get_slice_extent())
	, m_reduced_count(plan.get_reduced_slice_layout().compute_element_count())
	, m_image_count(plan.get_image_layout().compute_element_count())
	, m_slice(plan.get_slice_extent() * (plan.get_slice_extent() / 2 + 1))
	, m_sums(plan.get_element_layout().compute_element_count())
	, m_has_phases(plan.get_shift_layout().compute_element_count())
	, m_cross(m_has_phases.size())
	, m_radial(nullptr)
	, m_shifts(nullptr)
{
	m_phases.resize(m_has_phases.size());
	m_live_shifts.reserve(m_has_phases.size());
	m_live_elements.reserve(m_has_phases.size());
}

template <typename T, typename Transfer>
template <typename... Ins>
inline
void slice_matching_task<T, Transfer>::run(
	std::size_t kept_slice,
	T *output,
	const std::tuple<const Ins*...> &inputs
)
{
	using plan_type = slice_matching_layout_plan;

	m_plan->get_kept_slice_layout().seek(m_kept_cursor, kept_slice);
	const auto kept = m_kept_cursor.get_offsets();
	const auto *scores =
		std::get<plan_type::score_input>(inputs) +
		kept[plan_type::score_input];
	auto *results = output + kept[m_plan->get_output_operand()];

	std::fill(m_sums.begin(), m_sums.end(), 0.0);
	if (m_disc.get_last_shell() >= 0 && has_live_score(scores))
	{
		const T unit_weight(1);
		const auto &reduced_layout = m_plan->get_reduced_slice_layout();
		const auto &image_layout = m_plan->get_image_layout();
		for (std::size_t slice = 0; slice < m_reduced_count; ++slice)
		{
			reduced_layout.seek(m_reduced_cursor, slice);
			const auto reduced = m_reduced_cursor.get_offsets();
			m_extractor->extract(
				loop_schedule(),
				m_slice.data(),
				std::get<plan_type::volume_input>(inputs) +
					kept[plan_type::volume_input] +
					reduced[plan_type::volume_input],
				std::get<plan_type::transform_input>(inputs) +
					kept[plan_type::transform_input] +
					reduced[plan_type::transform_input],
				&unit_weight,
				0,
				m_disc
			);

			for (std::size_t image = 0; image < m_image_count; ++image)
			{
				image_layout.seek(m_image_cursor, image);
				match_image(scores, inputs);
			}
		}
	}

	write_scores(results, scores);
}

template <typename T, typename Transfer>
inline
bool slice_matching_task<T, Transfer>::has_live_score(const T *scores)
{
	const auto &layout = m_plan->get_element_layout();
	for (std::size_t element = 0; element < m_sums.size(); ++element)
	{
		layout.seek(m_element_cursor, element);
		const auto score = scores[m_element_cursor.get_offsets()[0]];
		if (score != -std::numeric_limits<T>::infinity())
		{
			return true;
		}
	}
	return false;
}

template <typename T, typename Transfer>
template <typename... Ins>
inline
void slice_matching_task<T, Transfer>::match_image(
	const T *scores,
	const std::tuple<const Ins*...> &inputs
)
{
	using plan_type = slice_matching_layout_plan;

	const auto kept = m_kept_cursor.get_offsets();
	const auto reduced = m_reduced_cursor.get_offsets();
	const auto image = m_image_cursor.get_offsets();
	const auto offset_of = [&] (std::size_t operand)
	{
		return kept[operand] + reduced[operand] + image[operand];
	};

	const auto *shifts =
		std::get<plan_type::shift_input>(inputs) +
		offset_of(plan_type::shift_input);
	if (shifts != m_shifts)
	{
		m_shifts = shifts;
		std::fill(m_has_phases.begin(), m_has_phases.end(), 0);
	}

	const auto &shift_layout = m_plan->get_shift_layout();
	const auto shift_stride =
		m_plan->get_input_core(plan_type::shift_input).get_stride(0);
	const auto element_operand = m_plan->get_element_operand();
	const auto *image_scores = scores + image[plan_type::score_input];
	m_live_shifts.clear();
	m_live_elements.clear();
	for (std::size_t shift = 0; shift < m_has_phases.size(); ++shift)
	{
		shift_layout.seek(m_shift_cursor, shift);
		const auto offsets = m_shift_cursor.get_offsets();
		const auto score = image_scores[offsets[plan_type::score_input]];
		if (score == -std::numeric_limits<T>::infinity())
		{
			continue;
		}

		m_live_shifts.push_back(shift);
		m_live_elements.push_back(
			static_cast<std::size_t>(
				image[element_operand] + offsets[element_operand]
			)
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
	if (m_live_shifts.empty())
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
		m_slice.data(),
		std::get<plan_type::image_input>(inputs) +
			offset_of(plan_type::image_input),
		transfer,
		m_weights,
		m_phases,
		make_span(m_live_shifts),
		m_cross.data()
	);
	for (std::size_t i = 0; i < m_live_shifts.size(); ++i)
	{
		m_sums[m_live_elements[i]] += 2.0 * m_cross[i] - power;
	}
}

template <typename T, typename Transfer>
inline
void slice_matching_task<T, Transfer>::write_scores(
	T *results,
	const T *scores
)
{
	const auto &layout = m_plan->get_element_layout();
	for (std::size_t element = 0; element < m_sums.size(); ++element)
	{
		layout.seek(m_element_cursor, element);
		const auto offsets = m_element_cursor.get_offsets();
		results[offsets[1]] = static_cast<T>(
			static_cast<double>(scores[offsets[0]]) + m_sums[element]
		);
	}
}

} // namespace cpu
} // namespace rexlib
