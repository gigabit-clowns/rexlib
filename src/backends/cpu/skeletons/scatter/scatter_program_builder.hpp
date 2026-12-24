// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/span.hpp>

#include <cstdint>
#include <memory>

namespace rexlib
{

class operand_descriptor;

namespace cpu
{

/**
 * @brief Program builder for the operations that accumulate, along the axis
 * they name, elements into the positions an operand holds.
 *
 * The output starts as the first input. Every element of the third input is
 * then accumulated into the element of the output that the element of the
 * second at the same place names along the axis. The output and the first
 * input have one extent along the axis, and the second and the third have
 * another. A sum at given positions is the scatter of a sum.
 *
 * Elements that go to the same place are accumulated in the order they have
 * along the axis, so the output is the same whatever the strides of the
 * operands and the number of threads.
 *
 * @tparam Op The operation type this builder targets. It has one output and
 * three inputs, the second int64, and its shape rule names the one axis.
 * @tparam Reducer The reducer that accumulates an element, as
 * scatter_kernel takes it, such as portable::sum_reducer.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 *
 * @see scatter_loop_functor
 */
template <
	typename Op,
	typename Reducer,
	template <typename...> class Support = rule_always_supported
>
class scatter_program_builder final
	: public rule_program_builder<
		scatter_program_builder<Op, Reducer, Support>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	/**
	 * @brief Plan the accumulation along the axis the operation names.
	 *
	 * The plan holds the output, then the first, the third and the second
	 * input.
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
	 * @brief Build the program running the accumulation.
	 *
	 * @tparam T Element type of the output and of the first and the third
	 * input.
	 * @param operation The operation.
	 * @param plan The planned iteration, moved from.
	 * @param output_element_types Element type of the output.
	 * @param input_element_types Element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 */
	template <typename T>
	std::shared_ptr<program> make_program(
		const Op &operation,
		scan_layout_plan &plan,
		type_list<T> output_element_types,
		type_list<T, std::int64_t, T> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cpu
} // namespace rexlib

#include "scatter_program_builder.inl"
