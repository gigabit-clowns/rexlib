// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "scan_plan.hpp"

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
 * @brief Builds the programs of a scan along the axis an operation names.
 *
 * Plans with core's @ref scan_layout_plan, line by line, and then splits
 * the layout of the lines for the kernels and plans the passes
 * (@ref scan_plan).
 *
 * The output may be the input. An output that overlaps the input otherwise
 * gives undefined results, as on the CPU.
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies, it has one output and one input, and its shape rule names the
 * one axis.
 * @tparam Launchers The kernels of the program. Its static `get()` returns
 * a @ref scan_launch_table with a launcher for every element type the type
 * rule of @p Op admits for its pivot. @ref reducer_scan_launchers is the
 * one of an operation that a portable reducer computes.
 */
template <typename Op, typename Launchers>
class scan_program_builder final
	: public rule_program_builder<
		scan_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	scan_program_builder() = default;

	/**
	 * @brief Plan the passes of the scan.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptor of the output.
	 * @param input_descriptors The descriptor of the input.
	 * @return scan_plan The plan.
	 */
	scan_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program for the element types of the operands.
	 *
	 * @tparam Out The element type of the output.
	 * @tparam In The element type of the input.
	 * @param operation The operation. Not read.
	 * @param plan The plan, moved from.
	 * @param output_element_types The element type of the output.
	 * @param input_element_types The element type of the input.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::logic_error If @p Launchers has no launcher for the
	 * element types.
	 */
	template <typename Out, typename In>
	std::shared_ptr<program> make_program(
		const Op &operation,
		scan_plan &plan,
		type_list<Out> output_element_types,
		type_list<In> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "scan_program_builder.inl"
