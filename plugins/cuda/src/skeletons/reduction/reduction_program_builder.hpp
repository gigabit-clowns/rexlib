// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_plan.hpp"

#include "../../loops/element_index_tags.hpp"

#include "../../dispatch/cuda_program_builder.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

#include <memory>

namespace rexlib
{

class command_queue;
class program;
class program_cache;

namespace cuda
{

/**
 * @brief Builds the programs of a reduction.
 *
 * Plans as the CPU does, with core's @ref reduction_layout_plan over the
 * axes and the keeping of dimensions the shape rule reads from the
 * operation, and then splits the layouts for the kernels and plans the
 * passes (@ref reduction_plan).
 *
 * An output that overlaps an input gives undefined results, as on the CPU.
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies, and it has one output.
 * @tparam Launchers The kernels of the program. Its static `get()` returns
 * a @ref reduction_launch_table with a launcher for every element type the
 * type rule of @p Op admits for its pivot, and its `indexing_type` says
 * which index its kernels are handed, which the builder plans the counters
 * of: @ref no_index_tag or @ref linear_index_tag.
 * @ref reducer_reduction_launchers is the one of an operation that a
 * portable reducer computes.
 */
template <typename Op, typename Launchers>
class reduction_program_builder final
	: public rule_program_builder<
		reduction_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	reduction_program_builder() = default;

	/**
	 * @brief Plan the passes of the reduction.
	 *
	 * For @ref linear_index_tag, the reduced layout holds after the inputs
	 * the counter of every reduced axis (@ref make_reduction_counter).
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptor of the output.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return reduction_plan The plan.
	 */
	reduction_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program for the element types of the operands.
	 *
	 * @tparam Outs The element type of the output.
	 * @tparam Ins The element type of each input.
	 * @param operation The operation. Not read.
	 * @param plan The plan, moved from.
	 * @param output_element_types The element type of the output.
	 * @param input_element_types The element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::logic_error If @p Launchers has no launcher for the
	 * element types.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		reduction_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "reduction_program_builder.inl"
