// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>
#include <rexlib/core/dispatch/reduce_map_layout_plan.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/platform/cpp_attributes.hpp>

#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that reduce along the axes they
 * name and then map every element with the result of the reduction.
 *
 * The axes split the operands into blocks. The program reduces every block
 * to one statistics element and then computes every output element from the
 * input elements and the statistics of its block. Normalizing along a set
 * of axes is the typical case.
 *
 * The program runs two loops over the whole of the operands and keeps the
 * statistics of every block between them, in a scratch buffer of the
 * program. See @ref reduce_map_loop_functor.
 *
 * @tparam Op The operation type this builder targets. Its shape rule names
 * the axes, and its outputs have the extents its inputs broadcast to.
 * @tparam Statistics Template over the element types of the inputs whose
 * `type` is that of the statistics of a block, which is trivially
 * copyable.
 * @tparam ReductionKernelFactory Factory producing the reduction kernel.
 * Invoked as factory(operation, output_types, input_types), with the
 * statistics as the only output type. The returned kernel is a vector
 * reduction kernel, as @ref run_reduction_vector_loop describes. An element
 * reduction kernel takes part wrapped in a @ref reduction_element_adaptor.
 * @tparam MapKernelFactory Factory producing the map kernel. Invoked as
 * factory(operation, output_types, input_types), with the statistics added
 * after the input types. The returned kernel is a run kernel, as
 * @ref run_elementwise_vector_loop describes.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 */
template <
	typename Op,
	template <typename...> class Statistics,
	typename ReductionKernelFactory,
	typename MapKernelFactory,
	template <typename...> class Support = rule_always_supported
>
class reduce_map_program_builder final
	: public rule_program_builder<
		reduce_map_program_builder<
			Op,
			Statistics,
			ReductionKernelFactory,
			MapKernelFactory,
			Support
		>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	/**
	 * @brief Plan the two loops for the axes the operation names.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return reduce_map_layout_plan The planned iteration.
	 */
	reduce_map_layout_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the reduction and the map.
	 *
	 * The program requires one scratch buffer, on the host, with room for
	 * the statistics of every block.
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
		reduce_map_layout_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	REXLIB_NO_UNIQUE_ADDRESS ReductionKernelFactory m_reduction_kernel_factory;
	REXLIB_NO_UNIQUE_ADDRESS MapKernelFactory m_map_kernel_factory;
};

} // namespace cpu
} // namespace rexlib

#include "reduce_map_program_builder.inl"
