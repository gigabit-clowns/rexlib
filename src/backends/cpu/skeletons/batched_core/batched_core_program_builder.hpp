// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>
#include <rexlib/core/platform/cpp_attributes.hpp>


#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <cstddef>
#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief How many of an operation's trailing axes, per operand, are core.
 *
 * Read from the shape rule of the operation: two for a matrix operand, one
 * for a vector operand.
 *
 * @tparam Op The operation type. Its shape rule must place the core axes
 * last, and describe one output and two inputs.
 */
template <typename Op>
struct batched_core_ranks
{
	using shape_rule_type = typename Op::shape_rule_type;

	static_assert(
		shape_rule_type::placement_type::placement == core_placement::trailing,
		"A batched core builder walks the trailing axes of its operands, so "
		"the operation's shape rule must place the core axes last."
	);

	static_assert(
		shape_rule_type::output_count == 1 && shape_rule_type::input_count == 2,
		"A batched core builder serves operations of one output and two inputs."
	);

	static REXLIB_CONST_CONSTEXPR std::size_t output = type_list_element<
		0,
		typename shape_rule_type::output_core_list_type
	>::type::axis_count;

	static REXLIB_CONST_CONSTEXPR std::size_t left = type_list_element<
		0,
		typename shape_rule_type::input_core_list_type
	>::type::axis_count;

	static REXLIB_CONST_CONSTEXPR std::size_t right = type_list_element<
		1,
		typename shape_rule_type::input_core_list_type
	>::type::axis_count;
};

/**
 * @brief Generic program builder for the matmul/matvec/vecmat family.
 *
 * These operations all walk broadcastable batch axes plus a small, fixed
 * number of trailing "core" axes per operand (see batched_core_layout_plan).
 * This builder owns the scaffolding shared by every one of them: operation
 * type check, operand-count validation, the batch/core split, and type
 * dispatch. cross is not one of them: its core axis is a caller-chosen
 * parameter rather than always the trailing one, so it implements
 * program_builder directly instead of going through this template.
 *
 * @tparam Op The operation type this builder targets. Its shape rule must
 * place the core axes last, as batched_core_ranks reads them.
 * @tparam KernelFactory Factory producing the per-batch-element kernel.
 * Invoked as factory(operation, output_types, input_types, plan), where the
 * type arguments are type_list-s of the resolved element types and plan is
 * the batched_core_layout_plan built for this call. The returned kernel is
 * invoked once per batch element as kernel(out_ptr, left_ptr, right_ptr).
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 */
template <
	typename Op,
	typename KernelFactory,
	template <typename...> class Support = rule_always_supported
>
class batched_core_program_builder final
	: public rule_program_builder<
		batched_core_program_builder<Op, KernelFactory, Support>,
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
	/**
	 * @brief Build the functor driving the batch loop.
	 *
	 * The kernel factory is handed the plan as well as the element types,
	 * the core extents being what decides which kernel to produce.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param plan The planned iteration, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @return The functor the program runs.
	 */
	template <typename... Outs, typename... Ins>
	auto make_loop_functor(
		const Op &operation,
		batched_core_layout_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types
	) const;

	using kernel_factory_type = KernelFactory;

	REXLIB_NO_UNIQUE_ADDRESS kernel_factory_type m_kernel_factory;
};

} // namespace cpu
} // namespace rexlib

/**
 * @brief Instantiate and auto-register a CPU matmul/matvec/vecmat family
 * program builder.
 *
 * @param name Identifier of the registration object.
 * @param op The operation type. Its shape rule must place the core axes
 * last.
 * @param kernel_factory Factory producing the per-batch-element kernel.
 */
#define REXLIB_REGISTER_BATCHED_CORE_PROGRAM_BUILDER(name, op, kernel_factory) \
	REXLIB_REGISTER_CPU_PROGRAM_BUILDER( \
		name, \
		::rexlib::cpu::batched_core_program_builder<op, kernel_factory> \
	)

/**
 * @brief Register a CPU batched core builder with a support predicate.
 *
 * Only needed when this backend supports a narrower set of element types
 * than the operation allows.
 *
 * @param name Identifier of the registration object.
 * @param op The operation type.
 * @param kernel_factory Factory producing the per-batch-element kernel.
 * @param ... The support predicate, followed by any further template
 * argument of the builder.
 */
#define REXLIB_REGISTER_BATCHED_CORE_PROGRAM_BUILDER_EX( \
	name, op, kernel_factory, ... \
) \
	REXLIB_REGISTER_CPU_PROGRAM_BUILDER( \
		name, \
		::rexlib::cpu::batched_core_program_builder< \
			op, kernel_factory, __VA_ARGS__ \
		> \
	)

#include "batched_core_program_builder.inl"
