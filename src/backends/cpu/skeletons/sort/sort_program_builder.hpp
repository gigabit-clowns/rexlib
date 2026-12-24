// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>

#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that sort an operand along the
 * axis they name.
 *
 * The output holds along the axis what the entry gives of every element of
 * the input: its value, or its position along the axis. Equal elements
 * keep their order.
 *
 * The output is the same whatever the strides of the operands and the
 * number of threads.
 *
 * @tparam Op The operation type this builder targets. It has one output and
 * one input, and its shape rule names the one axis.
 * @tparam Order The order of the sort, as sort_loop_functor takes it. It is
 * default constructed.
 * @tparam Entry The class template of what is sorted for each element, as
 * sort_loop_functor takes it.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 *
 * @see sort_loop_functor
 */
template <
	typename Op,
	typename Order,
	template <typename> class Entry,
	template <typename...> class Support = rule_always_supported
>
class sort_program_builder final
	: public rule_program_builder<
		sort_program_builder<Op, Order, Entry, Support>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	/**
	 * @brief Plan the sort along the axis the operation names, line by
	 * line.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return scan_layout_plan The planned iteration.
	 */
	scan_layout_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the sort.
	 *
	 * @tparam Out Element type of the output.
	 * @tparam In Element type of the input.
	 * @param operation The operation.
	 * @param plan The planned iteration, moved from.
	 * @param output_element_types Element type of the output.
	 * @param input_element_types Element type of the input.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 */
	template <typename Out, typename In>
	std::shared_ptr<program> make_program(
		const Op &operation,
		scan_layout_plan &plan,
		type_list<Out> output_element_types,
		type_list<In> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cpu
} // namespace rexlib

#include "sort_program_builder.inl"
