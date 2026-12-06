// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_task.hpp"

#include <backends/cpu/loops/claimed_loop.hpp>

#include <rexlib/core/span.hpp>

#include <algorithm>
#include <array>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Transfer, typename Statistic>
inline
slice_matching_task<T, Transfer, Statistic>::slice_matching_task(
	const slice_matching_layout_plan &plan,
	const slice_extractor<T> &extractor,
	const slice_disc &disc,
	const table_type &table,
	const loop_schedule &inner
)
	: m_plan(&plan)
	, m_extractor(&extractor)
	, m_disc(disc)
	, m_inner(inner)
	, m_writer(plan)
	, m_reduced_count(plan.get_reduced_slice_layout().compute_element_count())
	, m_image_count(plan.get_image_layout().compute_element_count())
	, m_marks_step_with_slices(false)
	, m_slice(plan.get_slice_extent() * (plan.get_slice_extent() / 2 + 1))
	, m_sums(
		plan.get_element_layout().compute_element_count() *
		plan.get_element_size()
	)
{
	const auto spreads_images = m_image_count > 1 && !plan.reduces_images();
	const auto matcher_count = spreads_images ? inner.get_concurrency() : 1;
	m_matchers.reserve(matcher_count);
	for (std::size_t i = 0; i < matcher_count; ++i)
	{
		m_matchers.emplace_back(plan, table);
	}

	const auto &reduced_layout = plan.get_reduced_slice_layout();
	for (std::size_t axis = 0; axis < reduced_layout.get_rank(); ++axis)
	{
		m_marks_step_with_slices =
			m_marks_step_with_slices ||
			reduced_layout.get_strides(Statistic::mark_index)[axis] != 0;
	}
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Outs, typename... Ins>
inline
void slice_matching_task<T, Transfer, Statistic>::run(
	std::size_t kept_slice,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs
)
{
	m_plan->get_kept_slice_layout().seek(m_kept_cursor, kept_slice);
	const auto kept = m_kept_cursor.get_offsets();

	std::fill(m_sums.begin(), m_sums.end(), 0.0);
	if (m_disc.get_last_shell() >= 0)
	{
		add_slices(kept, inputs);
	}

	write(kept, outputs, inputs, std::index_sequence_for<Outs...>());
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
void slice_matching_task<T, Transfer, Statistic>::add_slices(
	span<const std::ptrdiff_t> kept,
	const std::tuple<const Ins*...> &inputs
)
{
	const T unit_weight(1);
	const auto match_image = [&] (matcher_type &matcher, std::size_t image)
	{
		matcher.match(
			m_slice.data(),
			make_span(m_offsets),
			image,
			inputs,
			m_sums.data()
		);
	};

	m_offsets.assign(kept.begin(), kept.end());
	if (!m_marks_step_with_slices && !has_live_image(inputs))
	{
		return;
	}

	const auto &reduced_layout = m_plan->get_reduced_slice_layout();
	for (std::size_t slice = 0; slice < m_reduced_count; ++slice)
	{
		reduced_layout.seek(m_reduced_cursor, slice);
		const auto reduced = m_reduced_cursor.get_offsets();
		for (std::size_t operand = 0; operand < reduced.size(); ++operand)
		{
			m_offsets[operand] = kept[operand] + reduced[operand];
		}
		if (m_marks_step_with_slices && !has_live_image(inputs))
		{
			continue;
		}

		m_extractor->extract(
			m_inner,
			m_slice.data(),
			std::get<Statistic::volume_index>(inputs) +
				m_offsets[Statistic::volume_index],
			std::get<Statistic::transform_index>(inputs) +
				m_offsets[Statistic::transform_index],
			&unit_weight,
			0,
			m_disc
		);

		if (m_matchers.size() > 1)
		{
			run_claimed_loop(
				m_inner, m_image_count, make_span(m_matchers), match_image
			);
			continue;
		}
		for (std::size_t image = 0; image < m_image_count; ++image)
		{
			match_image(m_matchers.front(), image);
		}
	}
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
bool slice_matching_task<T, Transfer, Statistic>::has_live_image(
	const std::tuple<const Ins*...> &inputs
)
{
	auto &matcher = m_matchers.front();
	for (std::size_t image = 0; image < m_image_count; ++image)
	{
		if (matcher.has_live_shift(make_span(m_offsets), image, inputs))
		{
			return true;
		}
	}
	return false;
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Outs, typename... Ins, std::size_t... I>
inline
void slice_matching_task<T, Transfer, Statistic>::write(
	span<const std::ptrdiff_t> kept,
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	std::index_sequence<I...>
)
{
	const std::array<T*, sizeof...(Outs)> results = {{
		(std::get<I>(outputs) + kept[m_plan->get_output_operand(I)])...
	}};
	const std::array<const T*, sizeof...(Outs)> accumulators = {{
		(std::get<I>(inputs) + kept[I])...
	}};
	m_writer.write(
		make_span(results),
		make_span(accumulators),
		m_sums.data()
	);
}

} // namespace cpu
} // namespace rexlib
