// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../dispatch/cuda_program_builder.hpp"
#include "../../loops/kernel_layout.hpp"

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
 * @brief Builds the programs of an elementwise operation.
 *
 * The shape rule of the operation places every input in the frame of the
 * outputs, as on the CPU: an input without core axes broadcasts against the
 * axes before the core axes of the outputs, and an input with core axes
 * against every axis. The shape rule must place its core axes last, and the
 * core of the outputs must have a fixed number of axes.
 *
 * An output may be an input, element for element. Operands that overlap in
 * any other way give undefined results, as on the CPU.
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies.
 * @tparam Launchers The kernels of the program. Its static `get()` returns
 * an @ref elementwise_launch_table of as many outputs and inputs as @p Op
 * has, with a launcher for every element type the type rule of @p Op admits
 * for its pivot. @ref functor_elementwise_launchers is the one of an
 * operation that a portable functor computes.
 */
template <typename Op, typename Launchers>
class elementwise_program_builder final
	: public rule_program_builder<
		elementwise_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	elementwise_program_builder() = default;

	/**
	 * @brief Join the layouts of the operands into the one the kernel
	 * walks.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return kernel_layout The layout of every operand, the outputs first.
	 */
	kernel_layout make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program for the element types of the operands.
	 *
	 * @tparam Outs The element type of each output.
	 * @tparam Ins The element type of each input.
	 * @param operation The operation.
	 * @param layout The layout, moved from.
	 * @param output_element_types The element types of the outputs.
	 * @param input_element_types The element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::invalid_argument If @p Launchers has no launcher for the
	 * element types.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		kernel_layout &layout,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "elementwise_program_builder.inl"
