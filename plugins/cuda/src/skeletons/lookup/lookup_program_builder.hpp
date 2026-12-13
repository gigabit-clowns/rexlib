// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "lookup_launcher.hpp"
#include "lookup_plan.hpp"

#include "../elementwise/elementwise_launcher_binder.hpp"

#include "../../dispatch/cuda_program_builder.hpp"
#include "../../loops/element_index_tags.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <memory>
#include <vector>

namespace rexlib
{

class command_queue;
class program;
class program_cache;

namespace cuda
{

/**
 * @brief Builds the programs of an operation that computes every element of
 * its outputs from the cores of some of its inputs.
 *
 * The shape rule of the operation gives every operand a core, and the rest
 * of its axes are batch axes, broadcast across the operands, as on the CPU.
 * A thread computes one element of the outputs, together with the element
 * of every input that carries the core of the outputs. An input with a core
 * of its own is looked up: the kernel finds the first element of that core
 * in the batch element it computes, and its @ref lookup_core, and reads of
 * it what it needs.
 *
 * It plans with core's @ref lookup_layout_plan, then one
 * @ref kernel_layout over the outputs, the inputs and the indices, in the
 * order of memory of the outputs, whatever the axis of a core.
 *
 * An output may be an input that carries the core of the outputs, element
 * for element. An output that overlaps an input it looks up gives undefined
 * results, as on the CPU.
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies.
 * @tparam Launchers The kernels of the program. Its `indexing_type` tells
 * the indices its kernels are handed with every element,
 * @ref no_index_tag or @ref core_index_tag, the position along the core
 * axes of the frame. Its static `get()` returns a
 * @ref lookup_launch_table with an entry for every element type the type
 * rule of @p Op admits for its pivot.
 */
template <typename Op, typename Launchers>
class lookup_program_builder final
	: public rule_program_builder<
		lookup_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	lookup_program_builder() = default;

	/**
	 * @brief Join the operands into the layout the kernel walks, and split
	 * off the cores to look up.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return lookup_plan The layout and the cores.
	 * @throws std::invalid_argument If a core has more than
	 * @ref lookup_core::max_rank axes, or as @ref lookup_layout_plan does.
	 */
	lookup_plan make_plan(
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
		lookup_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	using indexing_type = typename Launchers::indexing_type;

	/**
	 * @brief Get the counters of a kernel that is handed no index, which
	 * are none.
	 */
	static std::vector<std::vector<std::size_t>> make_counters(
		span<const std::size_t> core_axes,
		no_index_tag
	);

	/**
	 * @brief Get the counter of the position along the core axes of the
	 * frame.
	 */
	static std::vector<std::vector<std::size_t>> make_counters(
		span<const std::size_t> core_axes,
		core_index_tag
	);
};

} // namespace cuda
} // namespace rexlib

#include "lookup_program_builder.inl"
