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
	const prepared_slice_volume_set<T> &volumes,
	const slice_disc &disc,
	const table_type &table,
	const slice_matching_tuning &tuning,
	const loop_schedule &inner
)
	: m_plan(&plan)
	, m_inner(inner)
	, m_writer(plan)
	, m_reduced_count(plan.get_reduced_slice_layout().compute_element_count())
	, m_image_count(plan.get_image_layout().compute_element_count())
	, m_sum_count(
		plan.get_element_layout().compute_element_count() *
		plan.get_element_size()
	)
	, m_round_size(1)
	, m_spreads_slices(false)
	, m_sums(m_sum_count)
{
	const auto thread_count = inner.get_concurrency();
	const auto spreads_images = m_image_count > 1 && !plan.reduces_images();
	const auto sum_bytes = std::max<std::size_t>(
		1, m_sum_count * sizeof(double)
	);
	const auto round_size = std::min(
		std::min(m_reduced_count, tuning.get_sum_byte_budget() / sum_bytes),
		thread_count * tuning.get_slices_per_thread()
	);
	m_spreads_slices =
		thread_count > 1 &&
		round_size > 1 &&
		(!spreads_images || m_reduced_count >= m_image_count);
	if (m_spreads_slices)
	{
		m_round_size = round_size;
	}

	const auto matcher_count =
		m_spreads_slices || spreads_images ? thread_count : 1;
	m_matchers.reserve(matcher_count);
	for (std::size_t i = 0; i < matcher_count; ++i)
	{
		m_matchers.emplace_back(plan, extractor, volumes, disc, table);
	}

	if (m_reduced_count > 1)
	{
		m_slice_sums.resize(m_round_size * m_sum_count);
	}
	m_is_live.resize(m_round_size);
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
	if (m_matchers.front().may_match(kept, inputs))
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
	for (
		std::size_t first = 0;
		first < m_reduced_count;
		first += m_round_size
	)
	{
		const auto count = std::min(m_round_size, m_reduced_count - first);
		if (m_spreads_slices)
		{
			run_claimed_loop(
				m_inner,
				count,
				make_span(m_matchers),
				[&] (matcher_type &matcher, std::size_t position)
				{
					add_slice(matcher, kept, first, position, inputs);
				}
			);
		}
		else
		{
			add_slice(m_matchers.front(), kept, first, 0, inputs);
		}

		fold_slices(first, count);
	}
}

template <typename T, typename Transfer, typename Statistic>
template <typename... Ins>
inline
void slice_matching_task<T, Transfer, Statistic>::add_slice(
	matcher_type &matcher,
	span<const std::ptrdiff_t> kept,
	std::size_t first_slice,
	std::size_t position,
	const std::tuple<const Ins*...> &inputs
)
{
	const auto slice = first_slice + position;
	m_is_live[position] = matcher.extract(
		kept, slice, inputs, m_spreads_slices ? m_inner.serial() : m_inner
	);
	if (!m_is_live[position])
	{
		return;
	}

	// The first slice adds to the sums of the kept slice, every other one
	// to sums of its own.
	auto *sums = m_sums.data();
	if (slice > 0)
	{
		sums = m_slice_sums.data() + position * m_sum_count;
		std::fill_n(sums, m_sum_count, 0.0);
	}

	if (!m_spreads_slices && m_matchers.size() > 1)
	{
		run_claimed_loop(
			m_inner,
			m_image_count,
			make_span(m_matchers),
			[&] (matcher_type &image_matcher, std::size_t image)
			{
				image_matcher.match_image(matcher, image, inputs, sums);
			}
		);
		return;
	}
	matcher.match_images(inputs, sums);
}

template <typename T, typename Transfer, typename Statistic>
inline
void slice_matching_task<T, Transfer, Statistic>::fold_slices(
	std::size_t first_slice,
	std::size_t count
) noexcept
{
	for (std::size_t position = 0; position < count; ++position)
	{
		if (first_slice + position == 0 || !m_is_live[position])
		{
			continue;
		}

		const auto *slice_sums =
			m_slice_sums.data() + position * m_sum_count;
		for (std::size_t i = 0; i < m_sum_count; ++i)
		{
			m_sums[i] += slice_sums[i];
		}
	}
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
