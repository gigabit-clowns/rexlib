// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>

#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>

#include <cstdint>
#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that select, along the axis
 * they name, the elements an order puts first.
 *
 * The first output holds the elements selected, each before the next, and
 * the second their positions along the axis. Both have along the axis the
 * extent the operation fixes, which is at most that of the input. The k
 * largest elements are the selection of the order that puts the larger
 * value first.
 *
 * The outputs are the same whatever the strides of the operands and the
 * number of threads.
 *
 * @tparam Op The operation type this builder targets. It has two outputs,
 * the second int64, and one input, and its shape rule names the one axis.
 * @tparam Order The order of the selection, as top_selection_heap takes it.
 * It is default constructed.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 *
 * @see top_selection_loop_functor
 */
template <
	typename Op,
	typename Order,
	template <typename...> class Support = rule_always_supported
>
class top_selection_program_builder final
	: public rule_program_builder<
		top_selection_program_builder<Op, Order, Support>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	/**
	 * @brief Plan the selection along the axis the operation names.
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
	 * @brief Build the program running the selection.
	 *
	 * @tparam T Element type of the input and of the first output.
	 * @param operation The operation.
	 * @param plan The planned iteration, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element type of the input.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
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

} // namespace cpu
} // namespace rexlib

#include "top_selection_program_builder.inl"
