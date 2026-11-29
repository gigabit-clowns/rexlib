// SPDX-License-Identifier: GPL-3.0-only

#include "core_reduce_map_kernel.hpp"

#include <backends/cpu/loops/elementwise_loop.hpp>
#include <backends/cpu/loops/parallel_grain.hpp>
#include <backends/cpu/loops/reduction_loop.hpp>

namespace rexlib
{
namespace cpu
{

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::core_reduce_map_kernel(
	Kernel kernel,
	core_reduction_layout_plan layouts,
	std::size_t core_count
)
	: m_kernel(std::move(kernel))
	, m_layouts(std::move(layouts))
	, m_core_count(core_count)
{
}

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
void core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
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
	if (m_core_count == 0)
	{
		return;
	}

	const std::tuple<const Ins*...> placed(inputs...);
	const auto statistics = reduce_passes(inner, placed);
	map(
		plan,
		inner,
		m_kernel.make_map(statistics, placed),
		placed,
		outputs...
	);
}

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
void core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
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
	if (m_core_count == 0)
	{
		return;
	}

	const std::tuple<const Ins*...> placed(inputs...);
	const auto statistics = reduce_passes(inner, placed);
	map(
		plan,
		inner,
		m_kernel.make_map(statistics, placed, counter),
		placed,
		outputs...
	);
}

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
std::size_t core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::get_element_cost() const noexcept
{
	return (Kernel::pass_count + 1) * m_core_count;
}

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
std::size_t core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::get_inner_count() const noexcept
{
	return m_core_count;
}

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
inline
auto core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::reduce_passes(
	const loop_schedule &inner,
	const std::tuple<const Ins*...> &inputs
) const -> statistics_type
{
	statistics_type statistics = {};
	for (std::size_t pass = 0; pass < Kernel::pass_count; ++pass)
	{
		statistics =
			reduce(inner, pass, statistics, inputs, statistic_indices());
	}
	return statistics;
}

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
template <std::size_t... Statistics>
inline
auto core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>::reduce(
	const loop_schedule &inner,
	std::size_t pass,
	const statistics_type &previous,
	const std::tuple<const Ins*...> &inputs,
	std::index_sequence<Statistics...>
) const -> statistics_type
{
	statistics_type result = {};
	run_indexed_reduction_vector_loop(
		m_kernel.make_reduction(pass, previous),
		m_layouts.get_scalar_layout(),
		m_layouts.get_reduced_layout(),
		m_core_count,
		std::make_tuple(&std::get<Statistics>(result)...),
		std::make_tuple(std::get<CoreInputs>(inputs)...),
		ReductionIndexing(),
		inner
	);
	return result;
}

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
template <typename Map>
inline
void core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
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
