// SPDX-License-Identifier: GPL-3.0-only

#include "scan_loop_functor.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/loops/batch_loop.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/layout_run_walk.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>

#include <algorithm>
#include <array>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Fold, typename Out, typename In>
inline
scan_loop_functor<Fold, Out, In>::scan_loop_functor(
	scan_kernel<Fold> kernel,
	scan_layout_plan plan,
	std::size_t minimum_block_count
)
	: m_kernel(std::move(kernel))
	, m_plan(std::move(plan))
	, m_minimum_block_count(minimum_block_count)
{
}

template <typename Fold, typename Out, typename In>
inline
void scan_loop_functor<Fold, Out, In>::operator()(
	const std::tuple<Out*> &outputs,
	const std::tuple<const In*> &inputs,
	const std::tuple<>& /*scratch*/,
	thread_pool &pool
) const
{
	const auto scan_count = m_plan.get_scan_count();
	const auto slab_count = m_plan.get_slab_count();
	if (scan_count == 0)
	{
		return;
	}

	const auto element_count = scan_count * slab_count;
	const auto block_count = slab_count / m_minimum_block_count;
	run_batch_loop(
		[this] (const loop_schedule &inner, Out *result, const In *value)
		{
			scan_batch_element(inner, result, value);
		},
		m_plan.get_batch_layout(),
		no_index_tag(),
		loop_schedule(pool, 1),
		element_count,
		block_count > 1 ? element_count : 0,
		std::get<0>(outputs),
		std::get<0>(inputs)
	);
}

template <typename Fold, typename Out, typename In>
inline
void scan_loop_functor<Fold, Out, In>::scan_batch_element(
	const loop_schedule &inner,
	Out *result,
	const In *value
) const
{
	const auto scan_count = m_plan.get_scan_count();
	const auto slab_count = m_plan.get_slab_count();
	if (slab_count == 1)
	{
		m_kernel.scan_line(
			result,
			m_plan.get_result_stride(),
			value,
			m_plan.get_value_stride(),
			scan_count
		);
		return;
	}

	const auto grain =
		std::max(m_minimum_block_count, grain_for_cost(scan_count));
	inner.with_grain(grain).run(
		slab_count,
		[this, result, value] (std::size_t begin, std::size_t end)
		{
			scan_block(begin, end, result, value);
		}
	);
}

template <typename Fold, typename Out, typename In>
inline
void scan_loop_functor<Fold, Out, In>::scan_block(
	std::size_t begin,
	std::size_t end,
	Out *result,
	const In *value
) const
{
	const auto &layout = m_plan.get_slab_layout();
	dispatch_inner_loop_strides(
		[&] (auto strides)
		{
			std::array<scan_run, REXLIB_MAXIMUM_SCAN_BLOCK_RUNS> runs;
			std::size_t run_count = 0;
			joint_cursor cursor;
			walk_layout_runs(
				layout,
				cursor,
				begin,
				end,
				[&] (std::size_t, std::size_t count)
				{
					if (run_count == runs.size())
					{
						scan_runs(
							make_span(runs.data(), run_count),
							strides,
							result,
							value
						);
						run_count = 0;
					}
					const auto offsets = cursor.get_offsets();
					runs[run_count] = scan_run(offsets[0], offsets[1], count);
					++run_count;
				}
			);
			scan_runs(
				make_span(runs.data(), run_count),
				strides,
				result,
				value
			);
		},
		layout,
		std::integral_constant<std::size_t, 2>()
	);
}

template <typename Fold, typename Out, typename In>
template <typename Strides>
inline
void scan_loop_functor<Fold, Out, In>::scan_runs(
	span<const scan_run> runs,
	const Strides &strides,
	Out *result,
	const In *value
) const
{
	const auto seed = make_elementwise_element_adaptor(
		[this] (Out *seeded, const In *first)
		{
			m_kernel.seed(seeded, first);
		}
	);
	const auto step = make_elementwise_element_adaptor(
		[this] (Out *next, const Out *previous, const In *added)
		{
			m_kernel.step(next, previous, added);
		}
	);
	const auto step_strides = std::make_tuple(
		std::get<0>(strides),
		std::get<0>(strides),
		std::get<1>(strides)
	);

	for (const auto &run : runs)
	{
		seed(
			std::make_tuple(
				result + run.get_result_offset(),
				value + run.get_value_offset()
			),
			strides,
			run.get_count()
		);
	}

	const auto result_stride = m_plan.get_result_stride();
	const auto value_stride = m_plan.get_value_stride();
	for (std::size_t i = 1; i < m_plan.get_scan_count(); ++i)
	{
		const Out *previous = result;
		result += result_stride;
		value += value_stride;
		for (const auto &run : runs)
		{
			step(
				std::make_tuple(
					result + run.get_result_offset(),
					previous + run.get_result_offset(),
					value + run.get_value_offset()
				),
				step_strides,
				run.get_count()
			);
		}
	}
}

} // namespace cpu
} // namespace rexlib
