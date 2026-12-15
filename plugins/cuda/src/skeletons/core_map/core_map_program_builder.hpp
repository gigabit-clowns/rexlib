// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core_map_launcher.hpp"
#include "core_map_plan.hpp"

#include "../../dispatch/cuda_program_builder.hpp"

#include <rexlib/core/backend_priority.hpp>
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
 * @brief Builds the programs of an operation that computes every position
 * of the core of its outputs from that position and a map built once per
 * batch element from the cores of its inputs: the CPU's core map.
 *
 * The shape rule of the operation gives every operand a core, and the rest
 * of its axes are batch axes, broadcast across the operands, as on the CPU.
 * It plans with core's @ref batched_core_layout_plan, as the batched-core
 * skeleton does, then the walk of the core of the outputs in the order of
 * their memory and how the threads share out the work
 * (@ref core_map_schedule): a block takes some batch elements and a span of
 * their cores, builds each map once in shared memory and computes the
 * positions with all its threads, or, when the batch lies closer in memory
 * than the core, a thread takes a batch element and a chunk of its core.
 *
 * No output may overlap an input: a block may build the map of a batch
 * element from its inputs after another block wrote its outputs. Operands
 * that overlap give undefined results, and nothing checks for it.
 *
 * @tparam Op The operation. Its type rule has one pivot, which an operand
 * supplies.
 * @tparam Launchers The kernels of the program. Its static `get()` returns a
 * @ref core_map_binder_table with an entry for every element type the type
 * rule of @p Op admits for its pivot.
 * @tparam Arguments Derives what the binders of @p Launchers take: invoked
 * with the operation and a @ref core_map_build_context, it returns the
 * arguments, as the `std::tuple` the binders are declared with. What it
 * derives on the host and the kernels read from the device, it puts in a
 * table it holds through the context. Default constructible.
 */
template <typename Op, typename Launchers, typename Arguments>
class core_map_program_builder final
	: public rule_program_builder<
		core_map_program_builder<Op, Launchers, Arguments>,
		cuda_program_builder,
		Op
	>
{
public:
	core_map_program_builder() = default;

	/**
	 * @brief Check what the base checks, and that a core map can walk the
	 * cores of the operands (@ref can_walk_cores).
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @param queue The queue.
	 * @return backend_priority The base's priority, or unsupported when a
	 * core map cannot walk the cores.
	 */
	backend_priority get_suitability(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const override;

	/**
	 * @brief Split every operand into its batch axes and its core, and plan
	 * the walk of the core.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return core_map_plan The plan.
	 * @throws std::invalid_argument If a core has more than
	 * @ref device_core::max_rank axes, if the core of the outputs has 2^32
	 * positions or more, or as @ref batched_core_layout_plan does.
	 */
	core_map_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program for the element types of the operands.
	 *
	 * @tparam Outs The element type of each output.
	 * @tparam Ins The element type of each input.
	 * @param operation The operation, which @p Arguments reads.
	 * @param plan The plan, moved from.
	 * @param output_element_types The element types of the outputs.
	 * @param input_element_types The element types of the inputs.
	 * @param queue The queue the program is built for, whose device the
	 * tables of @p Arguments are made on.
	 * @param cache The program cache, where those tables are kept, or null.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::logic_error If @p Launchers has no entry for the element
	 * types.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		core_map_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	using base_type = rule_program_builder<
		core_map_program_builder<Op, Launchers, Arguments>,
		cuda_program_builder,
		Op
	>;
};

} // namespace cuda
} // namespace rexlib

#include "core_map_program_builder.inl"
