// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "batched_core_launcher.hpp"
#include "batched_core_plan.hpp"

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
 * @brief Builds the programs of an operation that computes the core of its
 * outputs from the cores of its inputs, once per batch element.
 *
 * The shape rule of the operation gives every operand a core, and the rest
 * of its axes are batch axes, broadcast across the operands, as on the CPU.
 * A thread computes one batch element: it finds the first element of the
 * core of every operand there, and steps through the cores by their
 * @ref device_core, reading and writing what it needs.
 *
 * It plans with core's @ref batched_core_layout_plan, the CPU's too, then
 * one @ref kernel_layout over the batch axes of the outputs and the inputs.
 * The program is an @ref elementwise_program over the batch elements whose
 * launcher carries the cores.
 *
 * Every kernel reads the cores of its batch element before it writes any,
 * so an output may be an input that carries the core of the outputs,
 * exactly, as on the CPU. Operands that overlap in any other way give
 * undefined results, and nothing checks for it.
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies.
 * @tparam Launchers The kernels of the program. Its static `get()` returns a
 * @ref batched_core_launch_table with an entry for every element type the
 * type rule of @p Op admits for its pivot.
 */
template <typename Op, typename Launchers>
class batched_core_program_builder final
	: public rule_program_builder<
		batched_core_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	batched_core_program_builder() = default;

	/**
	 * @brief Split every operand into its batch axes and its core.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return batched_core_plan The layout and the cores.
	 * @throws std::invalid_argument If a core has more than
	 * @ref device_core::max_rank axes, or as @ref batched_core_layout_plan
	 * does.
	 */
	batched_core_plan make_plan(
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
	 * @param plan The plan, moved from.
	 * @param output_element_types The element types of the outputs.
	 * @param input_element_types The element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::logic_error If @p Launchers has no entry for the element
	 * types.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		batched_core_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "batched_core_program_builder.inl"
