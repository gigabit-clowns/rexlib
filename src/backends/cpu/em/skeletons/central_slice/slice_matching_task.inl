// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_task.hpp"

#include <backends/cpu/loops/claimed_loop.hpp>
#include <backends/cpu/loops/layout_run_walk.hpp>

#include <rexlib/core/span.hpp>

#include <algorithm>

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
	, m_reduced_count(plan.get_reduced_slice_layout().compute_element_count())
	, m_image_count(plan.get_image_layout().compute_element_count())
	, m_slice(plan.get_slice_extent() * (plan.get_slice_extent() / 2 + 1))
	, m_sums(plan.get_element_layout().compute_element_count())
{
	const auto spreads_images = m_image_count > 1 && !plan.reduces_images();
	const auto matcher_count = spreads_images ? inner.get_concurrency() : 1;
	m_matchers.reserve(matcher_count);
	for (std::size_t i = 0; i < matcher_count; ++i)
	{
		m_matchers.emplace_back(plan, table);
	}
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
void slice_matching_task<T, Transfer, Statistic>::run(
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

		const auto &reduced_layout = m_plan->get_reduced_slice_layout();
		for (std::size_t slice = 0; slice < m_reduced_count; ++slice)
		{
			reduced_layout.seek(m_reduced_cursor, slice);
			const auto reduced = m_reduced_cursor.get_offsets();
			m_offsets.assign(kept.begin(), kept.end());
			for (std::size_t operand = 0; operand < reduced.size(); ++operand)
			{
				m_offsets[operand] += reduced[operand];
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

	write_scores(results, scores);
}

template <typename T, typename Transfer, typename Statistic>
inline
bool slice_matching_task<T, Transfer, Statistic>::has_live_score(
	const T *scores
)
{
	const auto &layout = m_plan->get_element_layout();
	for (std::size_t element = 0; element < m_sums.size(); ++element)
	{
		layout.seek(m_element_cursor, element);
		const auto score = scores[m_element_cursor.get_offsets()[0]];
		if (score != Statistic::template get_skipping_mark<T>())
		{
			return true;
		}
	}
	return false;
}

template <typename T, typename Transfer, typename Statistic>
inline
void slice_matching_task<T, Transfer, Statistic>::write_scores(
	T *results,
	const T *scores
)
{
	const auto &layout = m_plan->get_element_layout();
	const auto has_axes = layout.get_rank() > 0;
	const auto score_stride = has_axes ? layout.get_strides(0)[0] : 0;
	const auto result_stride = has_axes ? layout.get_strides(1)[0] : 0;
	walk_layout_runs(
		layout,
		m_element_cursor,
		0,
		m_sums.size(),
		[&] (std::size_t element, std::size_t count)
		{
			const auto offsets = m_element_cursor.get_offsets();
			const auto *run_scores = scores + offsets[0];
			auto *run_results = results + offsets[1];
			for (std::size_t i = 0; i < count; ++i)
			{
				const auto step = static_cast<std::ptrdiff_t>(i);
				run_results[step * result_stride] = static_cast<T>(
					static_cast<double>(run_scores[step * score_stride]) +
					m_sums[element + i]
				);
			}
		}
	);
}

} // namespace cpu
} // namespace rexlib
