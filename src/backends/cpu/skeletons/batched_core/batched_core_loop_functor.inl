// SPDX-License-Identifier: GPL-3.0-only

#include "batched_core_loop_functor.hpp"

#include <backends/cpu/loops/batch_loop.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

namespace rexlib
{
namespace cpu
{

template <
	typename Kernel,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins
>
inline
batched_core_loop_functor<
	Kernel,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>
>::batched_core_loop_functor(Kernel kernel, batched_core_layout_plan plan)
	: m_kernel(std::move(kernel))
	, m_plan(std::move(plan))
{
}

template <
	typename Kernel,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins
>
inline
void batched_core_loop_functor<
	Kernel,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>
>::operator()(
	std::tuple<Outs*...> outputs,
	std::tuple<const Ins*...> inputs,
	std::tuple<>,
	thread_pool &pool
) const
{
	run(
		outputs,
		inputs,
		pool,
		std::index_sequence_for<Outs...>(),
		std::index_sequence_for<Ins...>()
	);
}

template <
	typename Kernel,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins
>
template <std::size_t... OutputIndices, std::size_t... InputIndices>
inline
void batched_core_loop_functor<
	Kernel,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>
>::run(
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	thread_pool &pool,
	std::index_sequence<OutputIndices...>,
	std::index_sequence<InputIndices...>
) const
{
	run_batch_loop(
		[this] (const loop_schedule &inner, auto... arguments)
		{
			m_kernel(m_plan, inner, arguments...);
		},
		m_plan.get_batch_layout(),
		batch_indexing_of<CoreIndexing>(),
		loop_schedule(pool, 1),
		m_kernel.get_element_cost(),
		m_kernel.get_inner_count(),
		std::get<OutputIndices>(outputs)...,
		std::get<InputIndices>(inputs)...
	);
}

} // namespace cpu
} // namespace rexlib
