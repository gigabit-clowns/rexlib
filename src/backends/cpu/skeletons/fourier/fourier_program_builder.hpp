// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>
#include <rexlib/core/platform/cpp_attributes.hpp>


#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <backends/cpu/skeletons/fourier/fourier_layout_plan.hpp>

#include <rexlib/core/meta/type_list.hpp>

#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Generic program builder for the Fourier transform family.
 *
 * Builds a CPU program that transforms one operand into another along the axes
 * the operation names, leaving every other axis as a batch dimension. It owns
 * the scaffolding the four transforms share: operation type check, operand
 * count validation, the reading of both operands' layouts into the shape,
 * strides and axes the transform is described by, and type dispatch. The
 * Transform performs the transform itself.
 *
 * The axes travel with the operation rather than with the call, so the whole
 * description of the iteration is settled once here and the program that
 * results holds nothing left to decide.
 *
 * @tparam Op The operation this builder targets. It must take one operand and
 * produce one, and its parameters must name the transformed axes through
 * get_axes().
 * @tparam Transform The transform to perform. It is built from the scaling
 * convention the operation carries, names which domain each operand lives in
 * through a static get_kind(), and performs the transform when invoked as
 * transform(plan, output, input) with the operand pointers already displaced
 * by their offsets. See @ref complex_fourier_transform,
 * @ref real_to_complex_fourier_transform and
 * @ref complex_to_real_fourier_transform.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 */
template <
	typename Op,
	typename Transform,
	template <typename...> class Support = rule_always_supported
>
class fourier_program_builder final
	: public rule_program_builder<
		fourier_program_builder<Op, Transform, Support>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	static_assert(
		Op::output_operand_count == 1,
		"A Fourier transform produces exactly one operand."
	);
	static_assert(
		Op::input_operand_count == 1,
		"A Fourier transform takes exactly one operand."
	);

	fourier_program_builder() noexcept = default;

	/**
	 * @brief Describe the transform over the operands.
	 *
	 * The axes travel with the operation, so the whole description is
	 * settled here, once per program rather than once per run.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return fourier_layout_plan The planned transform.
	 */
	fourier_layout_plan make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the transform.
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
		fourier_layout_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;


private:
	/**
	 * @brief Build the functor running the transform.
	 *
	 * There is no kernel factory: the transform is the functor's payload,
	 * and is built from the operation's own normalization.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param plan The planned transform, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @return The functor the program runs.
	 */
	template <typename... Outs, typename... Ins>
	auto make_loop_functor(
		const Op &operation,
		fourier_layout_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types
	) const;
};

} // namespace cpu
} // namespace rexlib

/**
 * @brief Instantiate and auto-register a CPU Fourier program builder.
 *
 * The operand element types are dispatched by interpreting the operation's own
 * typing rule, so the builder states nothing about typing.
 *
 * @param name Identifier of the registration object.
 * @param op The operation type.
 * @param transform The transform to perform.
 */
#define REXLIB_REGISTER_FOURIER_PROGRAM_BUILDER(name, op, transform) \
	REXLIB_REGISTER_CPU_PROGRAM_BUILDER( \
		name, \
		::rexlib::cpu::fourier_program_builder<op, transform> \
	)

/**
 * @brief Register a CPU Fourier program builder with a support predicate.
 *
 * Only needed when the transform supports a narrower set of element types
 * than the operation allows.
 *
 * @param name Identifier of the registration object.
 * @param op The operation type.
 * @param transform The transform to perform.
 * @param ... The support predicate, followed by any further template
 * argument of the builder.
 */
#define REXLIB_REGISTER_FOURIER_PROGRAM_BUILDER_EX( \
	name, op, transform, ... \
) \
	REXLIB_REGISTER_CPU_PROGRAM_BUILDER( \
		name, \
		::rexlib::cpu::fourier_program_builder< \
			op, transform, __VA_ARGS__ \
		> \
	)

#include "fourier_program_builder.inl"
