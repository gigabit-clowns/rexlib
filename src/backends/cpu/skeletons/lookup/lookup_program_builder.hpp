// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>
#include <rexlib/core/dispatch/lookup_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/platform/attributes.hpp>
#include <rexlib/core/span.hpp>

#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for operations that compute every element of their
 * outputs from the cores of some of their inputs.
 *
 * The shape rule of the operation gives every operand a core, and the rest
 * of its axes are batch axes, broadcast across the operands. The program
 * visits every element of the outputs, together with the element of every
 * input that carries the core of the outputs. An input with a core of its
 * own is looked up: the kernel is handed the first element of that core in
 * the batch element it is computing, and reads of it what it needs.
 *
 * One loop walks the batch axes and the core axes together, in the order
 * of the memory of the outputs, and its elements are spread over the
 * threads.
 *
 * The kernel factory is invoked as
 * `factory(operation, output_types, input_types, plan)`, where the type
 * arguments are type_list-s of the resolved element types and plan is the
 * core's lookup_layout_plan of the program, which holds the cores to look
 * up, without counters. The
 * kernel it returns is a run kernel, as run_elementwise_vector_loop
 * describes, over the outputs, in signature order, followed by the inputs,
 * in signature order.
 *
 * @tparam Op The operation. Its shape rule names its core axes, or places
 * them last with a fixed number of them.
 * @tparam KernelFactory The kernel factory.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 */
template <
	typename Op,
	typename KernelFactory,
	template <typename...> class Support = rule_always_supported
>
class lookup_program_builder final
	: public rule_program_builder<
		lookup_program_builder<Op, KernelFactory, Support>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	lookup_program_builder() noexcept = default;

	/**
	 * @brief Join the operands into the layout the loop walks, and split
	 * off the cores to look up.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return lookup_layout_plan The planned iteration.
	 */
	lookup_layout_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the loop.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param plan The planned iteration, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		lookup_layout_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	REXLIB_NO_UNIQUE_ADDRESS KernelFactory m_kernel_factory;
};

} // namespace cpu
} // namespace rexlib

#include "lookup_program_builder.inl"
