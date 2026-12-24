// SPDX-License-Identifier: GPL-3.0-only

#include "sort_loop_functor.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/loops/elementwise_loop.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/skeletons/sort/find_merge_split.hpp>
#include <backends/cpu/skeletons/sort/merge_sort.hpp>
#include <backends/cpu/skeletons/sort/merge_sorted.hpp>

#include <rexlib/core/binary/bit.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
sort_loop_functor<Order, Entry, Out, In>::sort_loop_functor(
	Order order,
	scan_layout_plan plan
)
	: m_order(std::move(order))
	, m_plan(std::move(plan))
	, m_result_step(0)
	, m_source_step(0)
	, m_block_size(1)
{
	REXLIB_ASSERT( m_plan.get_slab_count() == 1 );

	const auto &layout = m_plan.get_batch_layout();
	if (layout.get_rank() == 0)
	{
		return;
	}

	m_result_step = layout.get_strides(0)[0];
	m_source_step = layout.get_strides(1)[0];
	if (std::abs(m_source_step) < std::abs(m_plan.get_axis_stride(1)))
	{
		m_block_size = std::max<std::size_t>(
			REXLIB_SORT_BLOCK_BYTES / sizeof(entry_type),
			1
		);
	}
}

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
void sort_loop_functor<Order, Entry, Out, In>::operator()(
	const std::tuple<Out*> &outputs,
	const std::tuple<const In*> &inputs,
	const std::tuple<>& /*scratch*/,
	thread_pool &pool
) const
{
	const auto line_size = m_plan.get_axis_extent(1);
	const auto batch_count = m_plan.get_batch_layout().compute_element_count();
	if (line_size == 0 || batch_count == 0)
	{
		return;
	}

	const loop_schedule schedule(pool, 1);
	const auto thread_count = schedule.get_concurrency();
	const auto step_count = static_cast<std::size_t>(bit_width(line_size));
	const auto chunk_count = std::min(
		line_size,
		count_inner_chunks(step_count, line_size, thread_count)
	);
	const auto line_cost = line_size * step_count;
	const auto spreads_inside = chunk_count > 1 && should_split_inner_space(
		batch_count,
		line_size,
		thread_count,
		line_cost
	);

	Out *result = std::get<0>(outputs);
	const In *source = std::get<0>(inputs);
	if (spreads_inside)
	{
		sort_lines_by_chunks(schedule, chunk_count, result, source);
		return;
	}

	schedule.with_grain(grain_for_cost(line_cost)).run(
		batch_count,
		[&] (std::size_t begin, std::size_t end)
		{
			sort_lines(begin, end, result, source);
		}
	);
}

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
void sort_loop_functor<Order, Entry, Out, In>::sort_lines(
	std::size_t begin,
	std::size_t end,
	Out *result,
	const In *source
) const
{
	const auto line_size = m_plan.get_axis_extent(1);
	const auto block_size = std::min(m_block_size, end - begin);
	// NOLINTBEGIN(cppcoreguidelines-avoid-c-arrays)
	const auto entries =
		std::make_unique<entry_type[]>(block_size * line_size);
	const auto spare = std::make_unique<entry_type[]>(line_size);
	// NOLINTEND(cppcoreguidelines-avoid-c-arrays)

	run_elementwise_outer_loop_range(
		[&] (Out *results, const In *sources, std::size_t run_size)
		{
			for (std::size_t line = 0; line < run_size; line += block_size)
			{
				const auto offset = static_cast<std::ptrdiff_t>(line);
				const auto line_count = std::min(block_size, run_size - line);
				gather(
					line_count,
					0,
					line_size,
					sources + offset * m_source_step,
					entries.get()
				);
				for (std::size_t i = 0; i < line_count; ++i)
				{
					merge_sort(
						entries.get() + i * line_size,
						spare.get(),
						line_size,
						m_order
					);
				}
				scatter(
					line_count,
					0,
					line_size,
					entries.get(),
					results + offset * m_result_step
				);
			}
		},
		m_plan.get_batch_layout(),
		begin,
		end,
		result,
		source
	);
}

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
void sort_loop_functor<Order, Entry, Out, In>::sort_lines_by_chunks(
	const loop_schedule &schedule,
	std::size_t chunk_count,
	Out *result,
	const In *source
) const
{
	const auto line_size = m_plan.get_axis_extent(1);
	// NOLINTBEGIN(cppcoreguidelines-avoid-c-arrays)
	const auto entries = std::make_unique<entry_type[]>(line_size);
	const auto spare = std::make_unique<entry_type[]>(line_size);
	// NOLINTEND(cppcoreguidelines-avoid-c-arrays)

	const auto elements = schedule.with_grain(grain_for_cost(1));
	const auto sort_line = [&] (Out *line_result, const In *line)
	{
		elements.run(
			line_size,
			[&] (std::size_t begin, std::size_t end)
			{
				gather(1, begin, end, line, entries.get());
			}
		);
		const auto *sorted =
			sort_by_chunks(schedule, chunk_count, entries.get(), spare.get());
		elements.run(
			line_size,
			[&] (std::size_t begin, std::size_t end)
			{
				scatter(1, begin, end, sorted, line_result);
			}
		);
	};

	run_elementwise_loop(
		sort_line,
		m_plan.get_batch_layout(),
		no_index_tag(),
		loop_schedule(),
		result,
		source
	);
}

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
const typename sort_loop_functor<Order, Entry, Out, In>::entry_type*
sort_loop_functor<Order, Entry, Out, In>::sort_by_chunks(
	const loop_schedule &schedule,
	std::size_t chunk_count,
	entry_type *entries,
	entry_type *spare
) const
{
	const auto line_size = m_plan.get_axis_extent(1);
	const auto chunk_size = (line_size + chunk_count - 1) / chunk_count;
	schedule.with_grain(1).run(
		chunk_count,
		[&] (std::size_t first, std::size_t last)
		{
			for (auto chunk = first; chunk < last; ++chunk)
			{
				const auto begin = std::min(chunk * chunk_size, line_size);
				const auto end = std::min(begin + chunk_size, line_size);
				merge_sort(
					entries + begin,
					spare + begin,
					end - begin,
					m_order
				);
			}
		}
	);

	const auto elements = schedule.with_grain(grain_for_cost(1));
	for (auto size = chunk_size; size < line_size; size *= 2)
	{
		elements.run(
			line_size,
			[&] (std::size_t begin, std::size_t end)
			{
				merge_chunks(size, begin, end, entries, spare);
			}
		);
		std::swap(entries, spare);
	}
	return entries;
}

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
void sort_loop_functor<Order, Entry, Out, In>::merge_chunks(
	std::size_t chunk_size,
	std::size_t begin,
	std::size_t end,
	const entry_type *entries,
	entry_type *merged
) const noexcept
{
	const auto line_size = m_plan.get_axis_extent(1);
	auto position = begin;
	while (position < end)
	{
		const auto pair = position - position % (2 * chunk_size);
		const auto middle = std::min(pair + chunk_size, line_size);
		const auto pair_end = std::min(middle + chunk_size, line_size);
		const auto position_end = std::min(pair_end, end);
		const auto first_count = middle - pair;
		const auto second_count = pair_end - middle;
		const auto *first = entries + pair;
		const auto *second = entries + middle;
		const auto from = find_merge_split(
			first,
			first_count,
			second,
			second_count,
			position - pair,
			m_order
		);
		const auto to = find_merge_split(
			first,
			first_count,
			second,
			second_count,
			position_end - pair,
			m_order
		);
		merge_sorted(
			first + from,
			first + to,
			second + (position - pair - from),
			second + (position_end - pair - to),
			merged + position,
			m_order
		);
		position = position_end;
	}
}

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
void sort_loop_functor<Order, Entry, Out, In>::gather(
	std::size_t line_count,
	std::size_t begin,
	std::size_t end,
	const In *source,
	entry_type *entries
) const noexcept
{
	const auto line_size = m_plan.get_axis_extent(1);
	const auto stride = m_plan.get_axis_stride(1);
	for (auto i = begin; i < end; ++i)
	{
		const In *slab = source + static_cast<std::ptrdiff_t>(i) * stride;
		for (std::size_t j = 0; j < line_count; ++j)
		{
			const auto line = static_cast<std::ptrdiff_t>(j);
			entries[j * line_size + i] =
				entry_type(load(slab + line * m_source_step), i);
		}
	}
}

template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
inline
void sort_loop_functor<Order, Entry, Out, In>::scatter(
	std::size_t line_count,
	std::size_t begin,
	std::size_t end,
	const entry_type *entries,
	Out *result
) const noexcept
{
	const auto line_size = m_plan.get_axis_extent(1);
	const auto stride = m_plan.get_axis_stride(0);
	for (auto i = begin; i < end; ++i)
	{
		Out *slab = result + static_cast<std::ptrdiff_t>(i) * stride;
		for (std::size_t j = 0; j < line_count; ++j)
		{
			const auto line = static_cast<std::ptrdiff_t>(j);
			store(
				slab + line * m_result_step,
				entries[j * line_size + i].get_result()
			);
		}
	}
}

} // namespace cpu
} // namespace rexlib
