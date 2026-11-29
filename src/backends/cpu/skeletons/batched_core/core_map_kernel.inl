// SPDX-License-Identifier: GPL-3.0-only

#include "core_map_kernel.hpp"

#include <backends/cpu/loops/elementwise_loop.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>

namespace rexlib
{
namespace cpu
{

template <
	typename Maker,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
core_map_kernel<
	Maker,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::core_map_kernel(Maker maker, std::size_t core_count)
	: m_maker(std::move(maker))
	, m_core_count(core_count)
{
}

template <
	typename Maker,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
void core_map_kernel<
	Maker,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::operator()(
	const batched_core_layout_plan &plan,
	const loop_schedule &inner,
	Outs *...outputs,
	const Ins *...inputs
) const
{
	const std::tuple<const Ins*...> placed(inputs...);
	map(plan, inner, m_maker.make_map(placed), placed, outputs...);
}

template <
	typename Maker,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
void core_map_kernel<
	Maker,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::operator()(
	const batched_core_layout_plan &plan,
	const loop_schedule &inner,
	Outs *...outputs,
	const Ins *...inputs,
	std::size_t counter
) const
{
	const std::tuple<const Ins*...> placed(inputs...);
	map(plan, inner, m_maker.make_map(placed, counter), placed, outputs...);
}

template <
	typename Maker,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
std::size_t core_map_kernel<
	Maker,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::get_element_cost() const noexcept
{
	return m_core_count;
}

template <
	typename Maker,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
std::size_t core_map_kernel<
	Maker,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::get_inner_count() const noexcept
{
	return m_core_count;
}

template <
	typename Maker,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
template <typename Map>
inline
void core_map_kernel<
	Maker,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::map(
	const batched_core_layout_plan &plan,
	const loop_schedule &inner,
	const Map &kernel,
	const std::tuple<const Ins*...> &inputs,
	Outs *...outputs
) const
{
	run_indexed_elementwise_vector_loop(
		kernel,
		plan.get_core_layout(),
		CoreIndexing(),
		inner.with_grain(grain_for_cost(1)),
		outputs...,
		std::get<CoreInputs>(inputs)...
	);
}

} // namespace cpu
} // namespace rexlib
