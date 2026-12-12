// SPDX-License-Identifier: GPL-3.0-only

#include "reduce_map_loop_functor.hpp"

#include <backends/cpu/loops/elementwise_loop.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/loops/reduction_loop.hpp>

namespace rexlib
{
namespace cpu
{

template <
	typename Reduction,
	typename Map,
	typename Statistics,
	typename... Outs,
	typename... Ins
>
inline
reduce_map_loop_functor<
	Reduction,
	Map,
	Statistics,
	type_list<Outs...>,
	type_list<Ins...>
>::reduce_map_loop_functor(
	Reduction reduction,
	Map map,
	reduce_map_layout_plan plan
)
	: m_reduction(std::move(reduction))
	, m_map(std::move(map))
	, m_plan(std::move(plan))
{
}

template <
	typename Reduction,
	typename Map,
	typename Statistics,
	typename... Outs,
	typename... Ins
>
inline
void reduce_map_loop_functor<
	Reduction,
	Map,
	Statistics,
	type_list<Outs...>,
	type_list<Ins...>
>::operator()(
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	const std::tuple<Statistics*> &statistics,
	thread_pool &pool
) const
{
	const auto &layouts = m_plan.get_reduction_layouts();
	run_reduction_vector_loop(
		m_reduction,
		layouts.get_kept_layout(),
		layouts.get_reduced_layout(),
		layouts.get_reduction_count(),
		statistics,
		inputs,
		no_index_tag(),
		loop_schedule(pool, 1)
	);

	map(
		outputs,
		inputs,
		std::get<0>(statistics),
		loop_schedule(pool, grain_for_cost(1)),
		std::index_sequence_for<Outs...>(),
		std::index_sequence_for<Ins...>()
	);
}

template <
	typename Reduction,
	typename Map,
	typename Statistics,
	typename... Outs,
	typename... Ins
>
template <std::size_t... OutputIndices, std::size_t... InputIndices>
inline
void reduce_map_loop_functor<
	Reduction,
	Map,
	Statistics,
	type_list<Outs...>,
	type_list<Ins...>
>::map(
	const std::tuple<Outs*...> &outputs,
	const std::tuple<const Ins*...> &inputs,
	const Statistics *statistics,
	const loop_schedule &schedule,
	std::index_sequence<OutputIndices...>,
	std::index_sequence<InputIndices...>
) const
{
	run_elementwise_vector_loop(
		m_map,
		m_plan.get_map_layout(),
		no_index_tag(),
		schedule,
		std::get<OutputIndices>(outputs)...,
		std::get<InputIndices>(inputs)...,
		statistics
	);
}

} // namespace cpu
} // namespace rexlib
