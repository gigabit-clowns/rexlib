// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../dispatch/cuda_program_builder.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduce_map_layout_plan.hpp>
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
 * @brief Builds the programs of the operations that reduce along the axes
 * they name and then map every element with the result of the reduction.
 *
 * Plans as the CPU does, with core's @ref reduce_map_layout_plan over the
 * axes the shape rule reads from the operation, and then, once the
 * launchers give the size of the statistics, plans the passes of the
 * reduction and splits the map for the kernels (@ref reduce_map_plan).
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies, and its outputs have the extents its inputs broadcast to.
 * @tparam Launchers The kernels of the program. Its static `get()` returns
 * a @ref reduce_map_launch_table with launchers for every element type the
 * type rule of @p Op admits for its pivot. @ref reducer_map_launchers is
 * the one of an operation that a portable reducer and a portable functor
 * compute.
 */
template <typename Op, typename Launchers>
class reduce_map_program_builder final
	: public rule_program_builder<
		reduce_map_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	reduce_map_program_builder() = default;

	/**
	 * @brief Plan the iteration for the axes the operation names.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return reduce_map_layout_plan The layouts of the reduction and of the
	 * map.
	 */
	reduce_map_layout_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program for the element types of the operands.
	 *
	 * @tparam Outs The element type of each output.
	 * @tparam Ins The element type of each input.
	 * @param operation The operation. Not read.
	 * @param plan The layouts.
	 * @param output_element_types The element types of the outputs.
	 * @param input_element_types The element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::logic_error If @p Launchers has no launchers for the
	 * element types.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		reduce_map_layout_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "reduce_map_program_builder.inl"
