// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>
#include <rexlib/core/platform/cpp_attributes.hpp>


#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <memory>
#include <type_traits>

namespace rexlib
{

class joint_layout_builder;

namespace cpu
{

/**
 * @brief Generic program builder for the elementwise operation family.
 *
 * Builds a CPU program that runs a kernel over every element of the
 * outputs. The shape rule of the operation places every input in the
 * frame of the outputs: an input without core axes broadcasts against the
 * axes before the core axes of the outputs, and an input carrying core axes
 * broadcasts against every axis. The shape rule must place its core axes
 * last, and the core of the outputs must have a fixed number of axes.
 *
 * The builder owns the scaffolding shared by every elementwise operation:
 * operation type check, operand-count validation, joint layout construction
 * and type dispatch.
 *
 * @tparam Op The operation type this builder targets.
 * @tparam KernelFactory Factory producing the kernel. Invoked as
 * factory(operation, output_types, input_types), where operation is the
 * concrete @p Op and the type arguments are type_list-s of the resolved
 * element types. The returned kernel is a run kernel, as
 * @ref run_elementwise_vector_loop describes, over the outputs, in signature
 * order, followed by the inputs, in signature order, and it is handed the
 * index run of @p Indexing. An element kernel, invoked with one mutable
 * pointer per output, one const pointer per input and then the index of the
 * element, takes part wrapped in an @ref elementwise_element_adaptor. Use
 * default_kernel_factory for stateless kernels.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 * @tparam Indexing The index the kernel is handed after its operand pointers,
 * within the space of the outputs: nothing for @ref no_index_tag, the linear
 * index of the element as a `std::size_t` for @ref linear_index_tag, and its
 * @ref multidimensional_index for @ref multidimensional_index_tag.
 */
template <
	typename Op,
	typename KernelFactory,
	template <typename...> class Support = rule_always_supported,
	typename Indexing = no_index_tag
>
class elementwise_program_builder final
	: public rule_program_builder<
		elementwise_program_builder<
			Op,
			KernelFactory,
			Support,
			Indexing
		>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	elementwise_program_builder() noexcept = default;

	/**
	 * @brief Join the operand layouts into the one the loop walks.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return joint_layout The layout every operand is walked through,
	 * followed by the index operands of @p Indexing.
	 */
	joint_layout make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the elementwise loop.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param layout The joint layout, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		joint_layout &layout,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	using kernel_factory_type = KernelFactory;

	template <typename... Outs, typename... Ins>
	auto make_loop_functor(
		const Op &operation,
		joint_layout &layout,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types
	) const;

	void append_index_operands(
		joint_layout_builder &layout_builder,
		span<const operand_descriptor> output_descriptors,
		no_index_tag indexing
	) const noexcept;

	template <typename IndexTag>
	void append_index_operands(
		joint_layout_builder &layout_builder,
		span<const operand_descriptor> output_descriptors,
		IndexTag indexing
	) const;

	REXLIB_NO_UNIQUE_ADDRESS kernel_factory_type m_kernel_factory;
};

/**
 * @brief An elementwise builder handing its kernel the linear index of every
 * element.
 *
 * @tparam Op The operation type this builder targets.
 * @tparam KernelFactory Factory producing the per-element kernel.
 */
template <typename Op, typename KernelFactory>
using linear_indexed_elementwise_program_builder =
	elementwise_program_builder<
		Op,
		KernelFactory,
		rule_always_supported,
		linear_index_tag
	>;

/**
 * @brief An elementwise builder handing its kernel the coordinates of every
 * element.
 *
 * @tparam Op The operation type this builder targets.
 * @tparam KernelFactory Factory producing the per-element kernel.
 */
template <typename Op, typename KernelFactory>
using multidimensional_indexed_elementwise_program_builder =
	elementwise_program_builder<
		Op,
		KernelFactory,
		rule_always_supported,
		multidimensional_index_tag
	>;

} // namespace cpu
} // namespace rexlib

#include "elementwise_program_builder.inl"
