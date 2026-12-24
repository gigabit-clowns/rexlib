// SPDX-License-Identifier: GPL-3.0-only

#include "scatter_loop_functor.hpp"

#include <backends/cpu/loops/batch_loop.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <backends/cpu/skeletons/scan/scan_run_walk.hpp>

#include <algorithm>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Reducer, typename T>
inline
scatter_loop_functor<Reducer, T>::scatter_loop_functor(
	scan_layout_plan plan,
	std::size_t minimum_block_count
)
	: m_plan(std::move(plan))
	, m_kernel(m_plan.get_axis_stride(0), m_plan.get_axis_extent(0))
	, m_minimum_block_count(minimum_block_count)
	, m_steps_together(false)
{
	const auto &layout = m_plan.get_slab_layout();
	const auto result_steps = layout.get_strides(0);
	const auto value_steps = layout.get_strides(1);
	m_steps_together =
		m_plan.get_axis_stride(0) == m_plan.get_axis_stride(1) &&
		std::equal(
			result_steps.begin(),
			result_steps.end(),
			value_steps.begin()
		);
}

template <typename Reducer, typename T>
inline
void scatter_loop_functor<Reducer, T>::operator()(
	const std::tuple<T*> &outputs,
	const std::tuple<const T*, const std::int64_t*, const T*> &inputs,
	const std::tuple<>& /*scratch*/,
	thread_pool &pool
) const
{
	const auto slab_count = m_plan.get_slab_count();
	const auto line_cost =
		m_plan.get_axis_extent(0) + m_plan.get_axis_extent(2);
	const auto element_count = line_cost * slab_count;
	const auto block_count = slab_count / m_minimum_block_count;
	run_batch_loop(
		[this] (
			const loop_schedule &inner,
			T *result,
			const T *value,
			const T *addends,
			const std::int64_t *positions
		)
		{
			scatter_batch_element(inner, result, value, addends, positions);
		},
		m_plan.get_batch_layout(),
		no_index_tag(),
		loop_schedule(pool, 1),
		element_count,
		block_count > 1 ? element_count : 0,
		std::get<0>(outputs),
		std::get<0>(inputs),
		std::get<2>(inputs),
		std::get<1>(inputs)
	);
}

template <typename Reducer, typename T>
inline
void scatter_loop_functor<Reducer, T>::scatter_batch_element(
	const loop_schedule &inner,
	T *result,
	const T *value,
	const T *addends,
	const std::int64_t *positions
) const
{
	const auto in_place = result == value && m_steps_together;
	const auto slab_count = m_plan.get_slab_count();
	const auto addend_count = m_plan.get_axis_extent(2);
	if (slab_count == 1)
	{
		if (!in_place)
		{
			copy_line(result, value);
		}
		m_kernel(
			std::make_tuple(result, addends, positions),
			std::make_tuple(
				broadcasting_stride_tag(),
				m_plan.get_axis_stride(2),
				m_plan.get_axis_stride(3)
			),
			addend_count
		);
		return;
	}

	const auto grain = std::max(
		m_minimum_block_count,
		grain_for_cost(m_plan.get_axis_extent(0) + addend_count)
	);
	inner.with_grain(grain).run(
		slab_count,
		[&] (std::size_t begin, std::size_t end)
		{
			walk_scan_runs<4>(
				m_plan.get_slab_layout(),
				begin,
				end,
				[&] (span<const run_type> runs)
				{
					if (!in_place)
					{
						copy_runs(runs, result, value);
					}
					scatter_runs(runs, result, addends, positions);
				}
			);
		}
	);
}

template <typename Reducer, typename T>
inline
void scatter_loop_functor<Reducer, T>::copy_line(
	T *result,
	const T *value
) const noexcept
{
	std::copy_n(
		make_strided_pointer_iterator(value, m_plan.get_axis_stride(1)),
		m_plan.get_axis_extent(0),
		make_strided_pointer_iterator(result, m_plan.get_axis_stride(0))
	);
}

template <typename Reducer, typename T>
inline
void scatter_loop_functor<Reducer, T>::copy_runs(
	span<const run_type> runs,
	T *result,
	const T *value
) const
{
	const auto count = m_plan.get_axis_extent(0);
	const auto result_stride = m_plan.get_axis_stride(0);
	const auto value_stride = m_plan.get_axis_stride(1);
	dispatch_inner_loop_strides(
		[&] (auto strides)
		{
			T *copied = result;
			const T *source = value;
			for (std::size_t i = 0; i < count; ++i)
			{
				for (const auto &run : runs)
				{
					std::copy_n(
						make_strided_pointer_iterator(
							source + run.get_offset(1),
							std::get<1>(strides)
						),
						run.get_count(),
						make_strided_pointer_iterator(
							copied + run.get_offset(0),
							std::get<0>(strides)
						)
					);
				}
				copied += result_stride;
				source += value_stride;
			}
		},
		m_plan.get_slab_layout(),
		std::index_sequence<0, 1>()
	);
}

template <typename Reducer, typename T>
inline
void scatter_loop_functor<Reducer, T>::scatter_runs(
	span<const run_type> runs,
	T *result,
	const T *addends,
	const std::int64_t *positions
) const
{
	const auto count = m_plan.get_axis_extent(2);
	const auto addend_stride = m_plan.get_axis_stride(2);
	const auto position_stride = m_plan.get_axis_stride(3);
	dispatch_inner_loop_strides(
		[&] (auto strides)
		{
			const T *addend = addends;
			const std::int64_t *position = positions;
			for (std::size_t i = 0; i < count; ++i)
			{
				for (const auto &run : runs)
				{
					this->m_kernel(
						std::make_tuple(
							result + run.get_offset(0),
							addend + run.get_offset(2),
							position + run.get_offset(3)
						),
						strides,
						run.get_count()
					);
				}
				addend += addend_stride;
				position += position_stride;
			}
		},
		m_plan.get_slab_layout(),
		std::index_sequence<0, 2, 3>()
	);
}

} // namespace cpu
} // namespace rexlib
