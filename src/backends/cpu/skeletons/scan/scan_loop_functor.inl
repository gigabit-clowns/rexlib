// SPDX-License-Identifier: GPL-3.0-only

#include "scan_loop_functor.hpp"

#include <backends/cpu/loops/batch_loop.hpp>
#include <backends/cpu/loops/elementwise_loop.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Fold, typename Out, typename In>
inline
scan_loop_functor<Fold, Out, In>::scan_loop_functor(
	scan_kernel<Fold> kernel,
	scan_layout_plan plan
)
	: m_kernel(std::move(kernel))
	, m_plan(std::move(plan))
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

	run_batch_loop(
		[this] (const loop_schedule &inner, Out *result, const In *value)
		{
			scan_batch_element(inner, result, value);
		},
		m_plan.get_batch_layout(),
		no_index_tag(),
		loop_schedule(pool, 1),
		scan_count * slab_count,
		slab_count > 1 ? slab_count : 0,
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
	if (m_plan.get_slab_count() > 1)
	{
		scan_slabs(inner, result, value);
	}
	else
	{
		m_kernel.scan_line(
			result,
			m_plan.get_result_stride(),
			value,
			m_plan.get_value_stride(),
			m_plan.get_scan_count()
		);
	}
}

template <typename Fold, typename Out, typename In>
inline
void scan_loop_functor<Fold, Out, In>::scan_slabs(
	const loop_schedule &inner,
	Out *result,
	const In *value
) const
{
	const auto schedule = inner.with_grain(grain_for_cost(1));
	const auto result_stride = m_plan.get_result_stride();
	const auto value_stride = m_plan.get_value_stride();

	run_elementwise_loop(
		[this] (Out *seeded, const In *first)
		{
			m_kernel.seed(seeded, first);
		},
		m_plan.get_seed_layout(),
		no_index_tag(),
		schedule,
		result,
		value
	);

	const auto step = [this] (Out *next, const Out *previous, const In *added)
	{
		m_kernel.step(next, previous, added);
	};
	for (std::size_t i = 1; i < m_plan.get_scan_count(); ++i)
	{
		const Out *previous = result;
		result += result_stride;
		value += value_stride;
		run_elementwise_loop(
			step,
			m_plan.get_step_layout(),
			no_index_tag(),
			schedule,
			result,
			previous,
			value
		);
	}
}

} // namespace cpu
} // namespace rexlib
