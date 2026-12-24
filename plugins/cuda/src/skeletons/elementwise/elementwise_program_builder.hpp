// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "elementwise_launcher.hpp"
#include "elementwise_launcher_binder.hpp"
#include "no_functor_arguments.hpp"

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
 * A kernel that depends on where an element is, and not only on the values
 * there, is handed indices: the layout then holds, after the outputs and the
 * inputs, one operand for each, whose offset is the index.
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies, or alternatives of one such pivot each.
 * @tparam Launchers The kernels of the program. Its `indexing_type` tells
 * the indices its kernels are handed with every element, @ref no_index_tag
 * or @ref core_index_tag. Its static `get()` returns a table with an entry
 * for every element type the type rule of @p Op admits for its pivot, where
 * @ref pivot_type_index places it, over as many outputs and inputs as @p Op
 * has and the indices of `indexing_type`: an @ref elementwise_launch_table,
 * whose entries are launchers, or an @ref elementwise_binder_table, whose
 * entries make the launcher from arguments of the operation.
 * @ref functor_elementwise_launchers is the one of an operation that a
 * portable functor computes, and
 * @ref parametric_functor_elementwise_launchers the one of an operation
 * whose functor holds parameters of the operation.
 * @tparam FunctorArguments Reads from the operation what the binders of
 * @p Launchers take: invoked with the operation, it returns the arguments,
 * as the `std::tuple` the binders are declared with. Default constructible.
 * Not used with launchers, which take none.
 */
template <
	typename Op,
	typename Launchers,
	typename FunctorArguments = no_functor_arguments
>
class elementwise_program_builder final
	: public rule_program_builder<
		elementwise_program_builder<Op, Launchers, FunctorArguments>,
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
	 * @return kernel_layout The layout of every operand, the outputs first,
	 * followed by the index operands of the launchers.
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
	 * @throws std::logic_error If @p Launchers has no entry for the element
	 * types.
	 * @throws std::bad_cast If an argument of the operation does not
	 * convert to the element types.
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

private:
	using indexing_type = typename Launchers::indexing_type;
	using launcher_type = elementwise_launcher<
		Op::output_operand_count,
		Op::input_operand_count,
		indexing_type::count
	>;
	using bound_launcher_type = bound_elementwise_launcher<
		Op::output_operand_count,
		Op::input_operand_count,
		indexing_type::count
	>;

	/**
	 * @brief Get what the program launches for a launcher, which is the
	 * launcher itself.
	 */
	static bound_launcher_type bind_launcher(
		launcher_type launcher,
		const Op &operation
	);

	/**
	 * @brief Get what the program launches for a binder, which is the
	 * launcher it makes from the arguments of the operation.
	 */
	template <typename Arguments>
	static bound_launcher_type bind_launcher(
		elementwise_launcher_binder<
			Arguments,
			Op::output_operand_count,
			Op::input_operand_count,
			indexing_type::count
		> binder,
		const Op &operation
	);
};

} // namespace cuda
} // namespace rexlib

#include "elementwise_program_builder.inl"
