// SPDX-License-Identifier: GPL-3.0-only

#include "top_selection_loop_functor.hpp"

#include <backends/cpu/loops/elementwise_loop.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/scan/scan_run_walk.hpp>

#include <algorithm>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Order, typename T>
inline
top_selection_loop_functor<Order, T>::top_selection_loop_functor(
	Order order,
	scan_layout_plan plan
)
	: m_order(std::move(order))
	, m_plan(std::move(plan))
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
	const auto inside = spreads_inside(schedule.get_concurrency());
	const auto element_count =
		m_plan.get_axis_extent(2) * m_plan.get_slab_count();
	const auto outer = inside
		? loop_schedule()
		: schedule.with_grain(grain_for_cost(element_count));
	const auto inner = inside ? schedule : loop_schedule();

	run_elementwise_loop(
		[this, &inner] (T *values, std::int64_t *indices, const T *source)
		{
			select_batch_element(inner, values, indices, source);
		},
		m_plan.get_batch_layout(),
		no_index_tag(),
		outer,
		std::get<0>(outputs),
		std::get<1>(outputs),
		std::get<0>(inputs)
	);
}

template <typename Order, typename T>
inline
bool top_selection_loop_functor<Order, T>::spreads_inside(
	std::size_t thread_count
) const noexcept
{
	const auto batch_count =
		m_plan.get_batch_layout().compute_element_count();
	return
		std::min(m_plan.get_slab_count(), thread_count) >
		std::min(batch_count, thread_count);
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
		select_line(values, indices, source);
		return;
	}

	const auto &layout = m_plan.get_slab_layout();
	inner.with_grain(grain_for_cost(m_plan.get_axis_extent(2))).run(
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
	const auto kept_count = m_plan.get_axis_extent(0);
	const auto source_count = m_plan.get_axis_extent(2);
	const auto value_stride = m_plan.get_axis_stride(0);
	const auto index_stride = m_plan.get_axis_stride(1);
	const auto source_stride = m_plan.get_axis_stride(2);

	for (std::size_t i = 0; i < kept_count; ++i)
	{
		const auto position = static_cast<std::ptrdiff_t>(i);
		values[position * value_stride] = source[position * source_stride];
		indices[position * index_stride] = static_cast<std::int64_t>(i);
	}

	auto heap = make_heap(values, indices);
	heap.build();
	for (auto i = kept_count; i < source_count; ++i)
	{
		const T *offered =
			source + static_cast<std::ptrdiff_t>(i) * source_stride;
		if (m_order(load(offered), load(values)))
		{
			heap.replace_worst(*offered, static_cast<std::int64_t>(i));
		}
	}
	heap.sort();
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
	for (auto i = m_plan.get_axis_extent(0); i < source_count; ++i)
	{
		offer_slab(runs, i, values, indices, source);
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
void top_selection_loop_functor<Order, T>::offer_slab(
	span<const run_type> runs,
	std::size_t position,
	T *values,
	std::int64_t *indices,
	const T *source
) const noexcept
{
	const auto value_step = m_run_strides[0];
	const auto index_step = m_run_strides[1];
	const auto source_step = m_run_strides[2];
	const auto slab = static_cast<std::ptrdiff_t>(position) *
		m_plan.get_axis_stride(2);

	for (const auto &run : runs)
	{
		T *worst = values + run.get_offset(0);
		std::int64_t *where = indices + run.get_offset(1);
		const T *offered = source + run.get_offset(2) + slab;
		for (std::size_t j = 0; j < run.get_count(); ++j)
		{
			const auto line = static_cast<std::ptrdiff_t>(j);
			const T *candidate = offered + line * source_step;
			if (m_order(load(candidate), load(worst + line * value_step)))
			{
				make_heap(
					worst + line * value_step,
					where + line * index_step
				).replace_worst(
					*candidate,
					static_cast<std::int64_t>(position)
				);
			}
		}
	}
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
