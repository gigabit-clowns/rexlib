// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/batched_core/core_reduction_layout_plan.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/attributes.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <cstddef>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Batch element kernel that reduces the core of the outputs to
 * statistics, and then maps that core with them.
 *
 * One thread takes a batch element at a time. It runs every reduction over
 * the core and then the map, so that the core is read from memory once and
 * found in cache by the passes after the first.
 *
 * The kernel it wraps declares `statistics_type`, a tuple, a pair or an
 * array holding the statistics a reduction produces, and `pass_count`, the
 * number of reductions, at least one. It provides:
 * @code
 * reduction_kernel make_reduction(
 *     std::size_t pass,
 *     const statistics_type &previous
 * ) const;
 * map_kernel make_map(
 *     const statistics_type &statistics,
 *     const std::tuple<const Ins*...> &inputs
 *     [, std::size_t counter]
 * ) const;
 * @endcode
 * A reduction kernel is a vector reduction kernel, as
 * @ref run_reduction_vector_loop describes, whose inputs are the inputs
 * carrying the core of the outputs and whose outputs are the statistics.
 * The first reduction is handed value-initialized statistics. A map kernel
 * is a run kernel, as @ref run_elementwise_vector_loop describes, over the
 * outputs followed by the inputs carrying the core of the outputs. It is
 * made for each batch element from the statistics of the last reduction and
 * from every input placed there, and the counter for linear_index_tag.
 *
 * @tparam Kernel The kernel making the reductions and the map.
 * @tparam ReductionIndexing The index handed to the reduction kernels, over
 * the core axes in ascending order.
 * @tparam CoreIndexing The index within the core the plan carries, handed
 * to the map.
 * @tparam Outputs type_list of the output element types.
 * @tparam Inputs type_list of the input element types.
 * @tparam CoreInputs std::index_sequence of the inputs carrying the core of
 * the outputs.
 */
template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename Outputs,
	typename Inputs,
	typename CoreInputs
>
class core_reduce_map_kernel;

template <
	typename Kernel,
	typename ReductionIndexing,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
class core_reduce_map_kernel<
	Kernel,
	ReductionIndexing,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>
{
public:
	using statistics_type = typename Kernel::statistics_type;

	static_assert(
		Kernel::pass_count > 0,
		"A reduce-map kernel needs at least one reduction."
	);
	static_assert(
		sizeof...(CoreInputs) > 0,
		"A reduce-map kernel reduces the inputs carrying the core of the "
		"outputs, so it needs one of them."
	);

	/**
	 * @brief Construct the kernel.
	 *
	 * @param kernel The kernel making the reductions and the map.
	 * @param layouts The layouts the reductions walk.
	 * @param core_count The number of elements in the core of the outputs.
	 */
	core_reduce_map_kernel(
		Kernel kernel,
		core_reduction_layout_plan layouts,
		std::size_t core_count
	);

	/**
	 * @brief Reduce and map the core of a batch element.
	 *
	 * @param plan The plan of the program.
	 * @param inner The threads to spread every pass over.
	 * @param outputs The outputs, placed at the batch element.
	 * @param inputs The inputs, placed at the batch element.
	 */
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		Outs *...outputs,
		const Ins *...inputs
	) const;

	/**
	 * @brief Reduce and map the core of a batch element, with the counter.
	 *
	 * @param plan The plan of the program.
	 * @param inner The threads to spread every pass over.
	 * @param outputs The outputs, placed at the batch element.
	 * @param inputs The inputs, placed at the batch element.
	 * @param counter The batch part of the counter of the plan.
	 */
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		Outs *...outputs,
		const Ins *...inputs,
		std::size_t counter
	) const;

	/**
	 * @brief Get the cost of one batch element.
	 *
	 * @return std::size_t The number of elements in the core, once per pass
	 * and once for the map.
	 */
	std::size_t get_element_cost() const noexcept;

	/**
	 * @brief Get the iterations of a pass that may be spread.
	 *
	 * @return std::size_t The number of elements in the core.
	 */
	std::size_t get_inner_count() const noexcept;

private:
	using statistic_indices =
		std::make_index_sequence<std::tuple_size<statistics_type>::value>;

	statistics_type reduce_passes(
		const loop_schedule &inner,
		const std::tuple<const Ins*...> &inputs
	) const;

	template <std::size_t... Statistics>
	statistics_type reduce(
		const loop_schedule &inner,
		std::size_t pass,
		const statistics_type &previous,
		const std::tuple<const Ins*...> &inputs,
		std::index_sequence<Statistics...> statistic_indices
	) const;

	template <typename Map>
	void map(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		const Map &kernel,
		const std::tuple<const Ins*...> &inputs,
		Outs *...outputs
	) const;

	REXLIB_NO_UNIQUE_ADDRESS Kernel m_kernel;
	core_reduction_layout_plan m_layouts;
	std::size_t m_core_count;
};

} // namespace cpu
} // namespace rexlib

#include "core_reduce_map_kernel.inl"
