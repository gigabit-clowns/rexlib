// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>

#include <rexlib/core/dispatch/scan_layout_plan.hpp>

#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that scan an operand along the
 * axis they name.
 *
 * A scan keeps every partial result of a fold along the axis: the first
 * element of the result is the lift of the first value, and every other
 * element is the element before it with its value accumulated. A
 * cumulative sum is the scan of a sum.
 *
 * Every element is computed from the element stored before it, so the
 * result is the same whatever the strides of the operands and the number of
 * threads.
 *
 * @tparam Op The operation type this builder targets. It has one output and
 * one input, and its shape rule names the one axis.
 * @tparam Reducer The reducer of the scan, as scan_kernel takes it, such as
 * portable::sum_reducer.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 *
 * @see scan_loop_functor
 */
template <
	typename Op,
	typename Reducer,
	template <typename...> class Support = rule_always_supported
>
class scan_program_builder final
	: public rule_program_builder<
		scan_program_builder<Op, Reducer, Support>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	/**
	 * @brief Plan the scan along the axis the operation names.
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
	 * @brief Build the program running the scan.
	 *
	 * @tparam Out Element type of the result.
	 * @tparam In Element type of the value.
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

#include "scan_program_builder.inl"
