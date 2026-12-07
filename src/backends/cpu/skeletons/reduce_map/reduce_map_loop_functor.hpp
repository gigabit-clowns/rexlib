// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/reduce_map/reduce_map_layout_plan.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/cpp_attributes.hpp>

#include <cstddef>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

class loop_schedule;

/**
 * @brief Functor reducing every block to its statistics and then mapping
 * every element with the statistics of its block.
 *
 * It runs two loops over the whole iteration space. The first is
 * @ref run_reduction_vector_loop, with the statistics as its only output.
 * The second is @ref run_elementwise_vector_loop over the outputs, the
 * inputs and the statistics. Both walk memory in the order their layouts
 * choose, whatever the axes being reduced.
 *
 * The reduction finishes before the map starts, so an output may be an
 * input.
 *
 * @tparam Reduction The vector reduction kernel. Its `finalize` writes one
 * statistics element.
 * @tparam Map The run kernel of the map. Its operands are the outputs, the
 * inputs and the statistics, in that order.
 * @tparam Statistics The type of the statistics of a block.
 * @tparam Outputs A type_list of the element types of the outputs.
 * @tparam Inputs A type_list of the element types of the inputs.
 */
template <
	typename Reduction,
	typename Map,
	typename Statistics,
	typename Outputs,
	typename Inputs
>
class reduce_map_loop_functor;

template <
	typename Reduction,
	typename Map,
	typename Statistics,
	typename... Outs,
	typename... Ins
>
class reduce_map_loop_functor<
	Reduction,
	Map,
	Statistics,
	type_list<Outs...>,
	type_list<Ins...>
>
{
public:
	/**
	 * @brief Construct the functor.
	 *
	 * @param reduction The reduction kernel.
	 * @param map The map kernel.
	 * @param plan The planned iteration.
	 */
	reduce_map_loop_functor(
		Reduction reduction,
		Map map,
		reduce_map_layout_plan plan
	);

	/**
	 * @brief Run the reduction and then the map.
	 *
	 * @param outputs Base pointer of each output.
	 * @param inputs Base pointer of each input.
	 * @param statistics Storage for one statistics element per block. It
	 * does not need to be initialized.
	 * @param pool The threads to spread both loops over.
	 */
	void operator()(
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs,
		const std::tuple<Statistics*> &statistics,
		thread_pool &pool
	) const;

private:
	template <std::size_t... OutputIndices, std::size_t... InputIndices>
	void map(
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs,
		const Statistics *statistics,
		const loop_schedule &schedule,
		std::index_sequence<OutputIndices...>,
		std::index_sequence<InputIndices...>
	) const;

	REXLIB_NO_UNIQUE_ADDRESS Reduction m_reduction;
	REXLIB_NO_UNIQUE_ADDRESS Map m_map;
	reduce_map_layout_plan m_plan;
};

} // namespace cpu
} // namespace rexlib

#include "reduce_map_loop_functor.inl"
