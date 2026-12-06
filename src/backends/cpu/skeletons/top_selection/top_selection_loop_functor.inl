// SPDX-License-Identifier: GPL-3.0-only

#include "top_selection_loop_functor.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/loops/batch_loop.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/scan/scan_run_walk.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Order, typename T>
inline
top_selection_loop_functor<Order, T>::top_selection_loop_functor(
	Order order,
	scan_layout_plan plan,
	std::size_t minimum_block_count
)
	: m_order(std::move(order))
	, m_plan(std::move(plan))
	, m_minimum_block_count(minimum_block_count)
	, m_run_strides()
{
	const auto &layout = m_plan.get_slab_layout();
	for (std::size_t operand = 0; operand < m_run_strides.size(); ++operand)
	{
		const auto strides = layout.get_strides(operand);
		m_run_strides[operand] = strides.empty() ? 0 : strides[0];
	}
}

template <typename Order, typename T>
inline
void top_selection_loop_functor<Order, T>::operator()(
	const std::tuple<T*, std::int64_t*> &outputs,
	const std::tuple<const T*> &inputs,
	const std::tuple<>& /*scratch*/,
	thread_pool &pool
) const
{
	if (m_plan.get_axis_extent(0) == 0)
	{
		return;
	}

	const loop_schedule schedule(pool, 1);
	const auto slab_count = m_plan.get_slab_count();
	const auto element_count = m_plan.get_axis_extent(2) * slab_count;
	const auto batch_count =
		m_plan.get_batch_layout().compute_element_count();
	const auto block_count = slab_count / m_minimum_block_count;
	const auto chunk_count = count_line_chunks(schedule.get_concurrency());
	const auto spreads_inside =
		slab_count > 1 ? block_count > 1 : chunk_count > batch_count;
	run_batch_loop(
		[this] (
			const loop_schedule &inner,
			T *values,
			std::int64_t *indices,
			const T *source
		)
		{
			select_batch_element(inner, values, indices, source);
		},
		m_plan.get_batch_layout(),
		no_index_tag(),
		schedule,
		element_count,
		spreads_inside ? element_count : 0,
		std::get<0>(outputs),
		std::get<1>(outputs),
		std::get<0>(inputs)
	);
}

template <typename Order, typename T>
inline
std::size_t top_selection_loop_functor<Order, T>::count_line_chunks(
	std::size_t thread_count
) const noexcept
{
	if (thread_count < 2)
	{
		return 1;
	}

	const auto source_count = m_plan.get_axis_extent(2);
	const auto ratio = source_count / m_plan.get_axis_extent(0);
	auto result = count_inner_chunks(1, source_count, thread_count);
	while (result > 1 && result * result > ratio)
	{
		--result;
	}
	return result;
}

template <typename Order, typename T>
inline
void top_selection_loop_functor<Order, T>::select_batch_element(
	const loop_schedule &inner,
	T *values,
	std::int64_t *indices,
	const T *source
) const
{
	const auto slab_count = m_plan.get_slab_count();
	if (slab_count == 1)
	{
		const auto chunk_count = count_line_chunks(inner.get_concurrency());
		if (chunk_count > 1)
		{
			select_line_by_chunks(inner, chunk_count, values, indices, source);
		}
		else
		{
			select_line(values, indices, source);
		}
		return;
	}

	const auto &layout = m_plan.get_slab_layout();
	const auto grain = std::max(
		m_minimum_block_count,
		grain_for_cost(m_plan.get_axis_extent(2))
	);
	inner.with_grain(grain).run(
		slab_count,
		[&] (std::size_t begin, std::size_t end)
		{
			walk_scan_runs<3>(
				layout,
				begin,
				end,
				[&] (span<const run_type> runs)
				{
					select_runs(runs, values, indices, source);
				}
			);
		}
	);
}

template <typename Order, typename T>
inline
void top_selection_loop_functor<Order, T>::select_line(
	T *values,
	std::int64_t *indices,
	const T *source
) const noexcept
{
	select_range(
		values,
		m_plan.get_axis_stride(0),
		indices,
		m_plan.get_axis_stride(1),
		source,
		0,
		m_plan.get_axis_extent(2)
	).sort();
}

template <typename Order, typename T>
inline
void top_selection_loop_functor<Order, T>::select_line_by_chunks(
	const loop_schedule &inner,
	std::size_t chunk_count,
	T *values,
	std::int64_t *indices,
	const T *source
) const
{
	const auto kept_count = m_plan.get_axis_extent(0);
	const auto source_count = m_plan.get_axis_extent(2);
	const auto chunk_size = source_count / chunk_count;
	const auto longer_count = source_count % chunk_count;
	const auto spare_count = (chunk_count - 1) * kept_count;
	// NOLINTBEGIN(cppcoreguidelines-avoid-c-arrays)
	const auto spare_values = std::make_unique<T[]>(spare_count);
	const auto spare_indices = std::make_unique<std::int64_t[]>(spare_count);
	// NOLINTEND(cppcoreguidelines-avoid-c-arrays)

	inner.with_grain(1).run(
		chunk_count,
		[&] (std::size_t first, std::size_t last)
		{
			for (auto chunk = first; chunk < last; ++chunk)
			{
				const auto begin =
					chunk * chunk_size + std::min(chunk, longer_count);
				const auto end =
					begin + chunk_size + (chunk < longer_count ? 1 : 0);
				if (chunk == 0)
				{
					select_range(
						values,
						m_plan.get_axis_stride(0),
						indices,
						m_plan.get_axis_stride(1),
						source,
						begin,
						end
					);
					continue;
				}

				const auto spare = (chunk - 1) * kept_count;
				T *chunk_values = spare_values.get() + spare;
				std::int64_t *chunk_indices = spare_indices.get() + spare;
				select_range(
					chunk_values,
					1,
					chunk_indices,
					1,
					source,
					begin,
					end
				).sort();
			}
		}
	);

	auto heap = make_heap(values, indices);
	for (std::size_t spare = 0; spare < spare_count; spare += kept_count)
	{
		for (std::size_t i = 0; i < kept_count; ++i)
		{
			const auto kept =
				heap.offer(spare_values[spare + i], spare_indices[spare + i]);
			if (!kept)
			{
				break;
			}
		}
	}
	heap.sort();
}

template <typename Order, typename T>
inline
typename top_selection_loop_functor<Order, T>::heap_type
top_selection_loop_functor<Order, T>::select_range(
	T *values,
	std::ptrdiff_t value_stride,
	std::int64_t *indices,
	std::ptrdiff_t index_stride,
	const T *source,
	std::size_t begin,
	std::size_t end
) const noexcept
{
	const auto kept_count = m_plan.get_axis_extent(0);
	const auto source_stride = m_plan.get_axis_stride(2);
	const T *first =
		source + static_cast<std::ptrdiff_t>(begin) * source_stride;

	for (std::size_t i = 0; i < kept_count; ++i)
	{
		const auto position = static_cast<std::ptrdiff_t>(i);
		values[position * value_stride] = first[position * source_stride];
		indices[position * index_stride] =
			static_cast<std::int64_t>(begin + i);
	}

	heap_type heap(
		m_order,
		values,
		value_stride,
		indices,
		index_stride,
		kept_count
	);
	heap.build();
	const std::size_t group_size = REXLIB_TOP_SELECTION_GROUP_SIZE;
	const auto contiguous = source_stride == 1;
	auto asks_group = false;
	auto position = begin + kept_count;
	while (position < end)
	{
		const auto group_end = std::min(position + group_size, end);
		const auto leaves_out =
			asks_group &&
			!line_keeps_any(source + position, values, group_end - position);
		if (!leaves_out)
		{
			const auto kept_in_group =
				offer_range(heap, values, source, position, group_end);
			asks_group = contiguous && kept_in_group < 2;
		}
		position = group_end;
	}
	return heap;
}

template <typename Order, typename T>
inline
std::size_t top_selection_loop_functor<Order, T>::offer_range(
	heap_type &heap,
	const T *worst,
	const T *source,
	std::size_t begin,
	std::size_t end
) const noexcept
{
	const auto source_stride = m_plan.get_axis_stride(2);
	std::size_t result = 0;
	for (auto i = begin; i < end; ++i)
	{
		const T *offered =
			source + static_cast<std::ptrdiff_t>(i) * source_stride;
		if (m_order(load(offered), load(worst)))
		{
			heap.replace_worst(*offered, static_cast<std::int64_t>(i));
			++result;
		}
	}
	return result;
}

template <typename Order, typename T>
inline
void top_selection_loop_functor<Order, T>::select_runs(
	span<const run_type> runs,
	T *values,
	std::int64_t *indices,
	const T *source
) const noexcept
{
	const auto value_step = m_run_strides[0];
	const auto index_step = m_run_strides[1];

	keep_first_slabs(runs, values, indices, source);
	for (const auto &run : runs)
	{
		for (std::size_t j = 0; j < run.get_count(); ++j)
		{
			const auto line = static_cast<std::ptrdiff_t>(j);
			make_heap(
				values + run.get_offset(0) + line * value_step,
				indices + run.get_offset(1) + line * index_step
			).build();
		}
	}

	const auto source_count = m_plan.get_axis_extent(2);
	auto asks_groups = false;
	for (auto i = m_plan.get_axis_extent(0); i < source_count; ++i)
	{
		asks_groups =
			offer_slab(runs, i, asks_groups, values, indices, source);
	}

	for (const auto &run : runs)
	{
		for (std::size_t j = 0; j < run.get_count(); ++j)
		{
			const auto line = static_cast<std::ptrdiff_t>(j);
			make_heap(
				values + run.get_offset(0) + line * value_step,
				indices + run.get_offset(1) + line * index_step
			).sort();
		}
	}
}

template <typename Order, typename T>
inline
void top_selection_loop_functor<Order, T>::keep_first_slabs(
	span<const run_type> runs,
	T *values,
	std::int64_t *indices,
	const T *source
) const noexcept
{
	const auto kept_count = m_plan.get_axis_extent(0);
	const auto value_step = m_run_strides[0];
	const auto index_step = m_run_strides[1];
	const auto source_step = m_run_strides[2];

	for (std::size_t i = 0; i < kept_count; ++i)
	{
		const auto position = static_cast<std::ptrdiff_t>(i);
		for (const auto &run : runs)
		{
			T *kept = values + run.get_offset(0) +
				position * m_plan.get_axis_stride(0);
			std::int64_t *where = indices + run.get_offset(1) +
				position * m_plan.get_axis_stride(1);
			const T *taken = source + run.get_offset(2) +
				position * m_plan.get_axis_stride(2);
			for (std::size_t j = 0; j < run.get_count(); ++j)
			{
				const auto line = static_cast<std::ptrdiff_t>(j);
				kept[line * value_step] = taken[line * source_step];
				where[line * index_step] = static_cast<std::int64_t>(i);
			}
		}
	}
}

template <typename Order, typename T>
inline
bool top_selection_loop_functor<Order, T>::offer_slab(
	span<const run_type> runs,
	std::size_t position,
	bool asks_groups,
	T *values,
	std::int64_t *indices,
	const T *source
) const noexcept
{
	const std::size_t group_size = REXLIB_TOP_SELECTION_GROUP_SIZE;
	const auto contiguous = m_run_strides[0] == 1 && m_run_strides[2] == 1;
	const auto slab = static_cast<std::ptrdiff_t>(position) *
		m_plan.get_axis_stride(2);

	for (const auto &run : runs)
	{
		T *worst = values + run.get_offset(0);
		std::int64_t *where = indices + run.get_offset(1);
		const T *offered = source + run.get_offset(2) + slab;
		std::size_t line = 0;
		while (line < run.get_count())
		{
			const auto group_end =
				std::min(line + group_size, run.get_count());
			const auto leaves_out =
				asks_groups &&
				!lines_keep_any(offered + line, worst + line, group_end - line);
			if (!leaves_out)
			{
				const auto kept_in_group = offer_lines(
					position,
					line,
					group_end,
					worst,
					where,
					offered
				);
				asks_groups = contiguous && kept_in_group < 2;
			}
			line = group_end;
		}
	}
	return asks_groups;
}

template <typename Order, typename T>
inline
std::size_t top_selection_loop_functor<Order, T>::offer_lines(
	std::size_t position,
	std::size_t begin,
	std::size_t end,
	T *worst,
	std::int64_t *where,
	const T *offered
) const noexcept
{
	const auto value_step = m_run_strides[0];
	const auto index_step = m_run_strides[1];
	const auto source_step = m_run_strides[2];

	std::size_t result = 0;
	for (auto j = begin; j < end; ++j)
	{
		const auto line = static_cast<std::ptrdiff_t>(j);
		const T *candidate = offered + line * source_step;
		if (m_order(load(candidate), load(worst + line * value_step)))
		{
			make_heap(
				worst + line * value_step,
				where + line * index_step
			).replace_worst(*candidate, static_cast<std::int64_t>(position));
			++result;
		}
	}
	return result;
}

template <typename Order, typename T>
inline
bool top_selection_loop_functor<Order, T>::line_keeps_any(
	const T *offered,
	const T *worst,
	std::size_t count
) const noexcept
{
	const auto held = load(worst);
	unsigned kept = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		kept |= static_cast<unsigned>(
			m_order.branchless(load(offered + i), held)
		);
	}
	return kept != 0;
}

template <typename Order, typename T>
inline
bool top_selection_loop_functor<Order, T>::lines_keep_any(
	const T *offered,
	const T *worst,
	std::size_t count
) const noexcept
{
	unsigned kept = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		kept |= static_cast<unsigned>(
			m_order.branchless(load(offered + i), load(worst + i))
		);
	}
	return kept != 0;
}

template <typename Order, typename T>
inline
typename top_selection_loop_functor<Order, T>::heap_type
top_selection_loop_functor<Order, T>::make_heap(
	T *values,
	std::int64_t *indices
) const noexcept
{
	return heap_type(
		m_order,
		values,
		m_plan.get_axis_stride(0),
		indices,
		m_plan.get_axis_stride(1),
		m_plan.get_axis_extent(0)
	);
}

} // namespace cpu
} // namespace rexlib
