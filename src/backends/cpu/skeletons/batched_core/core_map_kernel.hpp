// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/attributes.hpp>

#include <cstddef>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Batch element kernel that maps the core of the outputs.
 *
 * For every batch element it makes a run kernel from the inputs placed
 * there, and runs it over the core layout of the plan: the outputs, in
 * order, followed by the inputs carrying the core of the outputs, with the
 * index run of @p CoreIndexing.
 *
 * The maker provides `make_map(inputs)`, or `make_map(inputs, counter)` for
 * linear_index_tag, where `inputs` is the tuple of every input placed at
 * the batch element and `counter` the batch part of the counter of the
 * plan. It returns a run kernel, as @ref run_elementwise_vector_loop
 * describes.
 *
 * @tparam Maker The maker of the run kernel of a batch element.
 * @tparam CoreIndexing The index within the core the plan carries.
 * @tparam Outputs type_list of the output element types.
 * @tparam Inputs type_list of the input element types.
 * @tparam CoreInputs std::index_sequence of the inputs carrying the core of
 * the outputs.
 */
template <
	typename Maker,
	typename CoreIndexing,
	typename Outputs,
	typename Inputs,
	typename CoreInputs
>
class core_map_kernel;

template <
	typename Maker,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins,
	std::size_t... CoreInputs
>
class core_map_kernel<
	Maker,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>,
	std::index_sequence<CoreInputs...>
>
{
public:
	/**
	 * @brief Construct the kernel.
	 *
	 * @param maker The maker of the run kernel of a batch element.
	 * @param core_count The number of elements in the core of the outputs.
	 */
	core_map_kernel(Maker maker, std::size_t core_count);

	/**
	 * @brief Map the core of a batch element.
	 *
	 * @param plan The plan of the program.
	 * @param inner The threads to spread the map over.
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
	 * @brief Map the core of a batch element, with the counter.
	 *
	 * @param plan The plan of the program.
	 * @param inner The threads to spread the map over.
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
	 * @brief Get the cost of mapping one batch element.
	 *
	 * @return std::size_t The number of elements in the core.
	 */
	std::size_t get_element_cost() const noexcept;

	/**
	 * @brief Get the iterations of a map that may be spread.
	 *
	 * @return std::size_t The number of elements in the core.
	 */
	std::size_t get_inner_count() const noexcept;

private:
	template <typename Map>
	void map(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		const Map &kernel,
		const std::tuple<const Ins*...> &inputs,
		Outs *...outputs
	) const;

	REXLIB_NO_UNIQUE_ADDRESS Maker m_maker;
	std::size_t m_core_count;
};

} // namespace cpu
} // namespace rexlib

#include "core_map_kernel.inl"
