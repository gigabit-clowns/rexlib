// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "top_selection_plan.hpp"

#include "../../dispatch/cuda_program_builder.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

#include <cstdint>
#include <memory>

namespace rexlib
{

class command_queue;
class program;
class program_cache;

namespace cuda
{

/**
 * @brief Builds the programs that select, along the axis an operation
 * names, the elements an order puts first.
 *
 * Plans with core's @ref scan_layout_plan, line by line, and then splits
 * the layout of the lines for the kernels and plans the launches
 * (@ref top_selection_plan).
 *
 * The first output holds the elements selected, each before the next, and
 * the second their positions along the axis. An element goes before
 * another as portable::ranks_before tells, so the outputs are those of the
 * CPU, whatever the strides of the operands. The outputs must not overlap
 * the input, as on the CPU.
 *
 * @tparam Op The operation. Its type rule has one pivot, which the input
 * supplies, it has two outputs, the second int64, and one input, and its
 * shape rule names the one axis.
 * @tparam Launchers The kernels of the program. Its static `get()` returns
 * a @ref top_selection_launch_table with a launcher for every element type
 * the type rule of @p Op admits for its pivot.
 * @ref order_top_selection_launchers is the one of a selection by a
 * portable order.
 */
template <typename Op, typename Launchers>
class top_selection_program_builder final
	: public rule_program_builder<
		top_selection_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	top_selection_program_builder() = default;

	/**
	 * @brief Plan the launches of the selection.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the values and of the
	 * indices.
	 * @param input_descriptors The descriptor of the input.
	 * @return scan_layout_plan The iteration, line by line; the program
	 * plans its launches from it and the device of its queue.
	 */
	scan_layout_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program for the element type of the input.
	 *
	 * @tparam T The element type of the input and of the values.
	 * @param operation The operation. Not read.
	 * @param plan The plan, moved from.
	 * @param output_element_types The element types of the outputs.
	 * @param input_element_types The element type of the input.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::logic_error If @p Launchers has no launcher for the
	 * element type.
	 */
	template <typename T>
	std::shared_ptr<program> make_program(
		const Op &operation,
		scan_layout_plan &plan,
		type_list<T, std::int64_t> output_element_types,
		type_list<T> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "top_selection_program_builder.inl"
