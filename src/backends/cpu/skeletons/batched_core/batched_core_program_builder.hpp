// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_indexing_tags.hpp>

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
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
 * @brief Program builder for operations that run a kernel once per batch
 * element.
 *
 * The shape rule of the operation gives every operand a core, and the rest
 * of its axes are batch axes, broadcast across the operands. The core axes
 * of the outputs are the ones the operation names, or its trailing ones. An
 * input carries that core, or has a core of its own, which lies where
 * split_own_core says.
 * The program visits every batch element and hands the kernel the operands
 * placed there. The batch elements are spread over the threads, or, when
 * they are too few, the kernel is handed the threads to spread its own
 * work over.
 *
 * The kernel factory is invoked as
 * `factory(operation, output_types, input_types, plan)`, where the type
 * arguments are type_list-s of the resolved element types and plan is the
 * batched_core_layout_plan of the program. The kernel it returns provides:
 *
 * @code
 * // The work of one batch element. The counter is handed for
 * // linear_index_tag alone: the batch part of the counter of the plan.
 * void operator()(
 *     const batched_core_layout_plan &plan,
 *     const loop_schedule &inner,
 *     Outs *...outputs,
 *     const Ins *...inputs
 *     [, std::size_t counter]
 * ) const;
 *
 * // What the work of one batch element costs, in units of one element of
 * // an elementwise loop.
 * std::size_t get_element_cost() const;
 *
 * // The iterations of that work that may be spread over the threads, or 0
 * // when it runs on one.
 * std::size_t get_inner_count() const;
 * @endcode
 *
 * The plan moves into the program once the kernel is made, so the kernel
 * copies what it needs of it, or reads it from the one it is handed.
 *
 * @tparam Op The operation. Its shape rule names its core axes, or places
 * them last with a fixed number of them.
 * @tparam KernelFactory The kernel factory.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 * @tparam CoreIndexing The index within the core the plan carries:
 * no_index_tag, linear_index_tag for the counter of
 * batched_core_layout_plan, or multidimensional_index_tag.
 */
template <
	typename Op,
	typename KernelFactory,
	template <typename...> class Support = rule_always_supported,
	typename CoreIndexing = no_index_tag
>
class batched_core_program_builder final
	: public rule_program_builder<
		batched_core_program_builder<
			Op,
			KernelFactory,
			Support,
			CoreIndexing
		>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	batched_core_program_builder() noexcept = default;

	/**
	 * @brief Split every operand into its batch axes and its core.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return batched_core_layout_plan The planned iteration.
	 */
	batched_core_layout_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the batch loop.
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
		batched_core_layout_plan &plan,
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

#include "batched_core_program_builder.inl"
