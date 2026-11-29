// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>

#include <rexlib/core/dispatch/program_builder_registry.hpp>


#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <memory>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief CPU program builder for cyclic axis shifts (fftshift/ifftshift).
 *
 * Both operations rearrange elements along a set of axes without changing
 * shape or type, differing only in how far each axis is shifted, so they
 * share this builder; @p ShiftPolicy supplies that one difference.
 *
 * @tparam Op The operation type, declared through
 * REXLIB_DECLARE_PARAMETRIC_OPERATION with parameters naming the shifted axes
 * through get_axes().
 * @tparam ShiftPolicy Provides
 * `static std::size_t shift_amount(std::size_t extent) noexcept`, the
 * distance an axis of that extent is cyclically shifted by.
 * @tparam Support Predicate over the element types the type rule resolves
 * its pivots to. It says which combinations this backend can execute, and
 * accepts every one by default.
 */
template <
	typename Op,
	typename ShiftPolicy,
	template <typename...> class Support = rule_always_supported
>
class roll_program_builder final
	: public rule_program_builder<
		roll_program_builder<Op, ShiftPolicy, Support>,
		cpu_program_builder,
		Op,
		Support
	>
{
public:
	roll_program_builder() noexcept = default;

	/**
	 * @brief Carve the shift into blocks that copy without wrapping.
	 *
	 * The wraparound lives entirely in how the blocks are carved out, so
	 * that what runs per element is a plain affine copy.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return std::vector<joint_layout> One layout per block.
	 */
	std::vector<joint_layout> make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the copy of the blocks.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param blocks The blocks to copy, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		std::vector<joint_layout> &blocks,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;

private:
	/**
	 * @brief Build the functor copying the blocks.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param blocks The blocks to copy, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @return The functor the program runs.
	 */
	template <typename... Outs, typename... Ins>
	auto make_loop_functor(
		const Op &operation,
		std::vector<joint_layout> &blocks,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types
	) const;
};

} // namespace cpu
} // namespace rexlib

/**
 * @brief Instantiate and auto-register a CPU roll program builder.
 *
 * @param name Identifier of the registration object.
 * @param op The operation type.
 * @param shift_policy The shift policy type.
 */
#define REXLIB_REGISTER_ROLL_PROGRAM_BUILDER(name, op, shift_policy) \
	REXLIB_REGISTER_CPU_PROGRAM_BUILDER( \
		name, \
		::rexlib::cpu::roll_program_builder<op, shift_policy> \
	)

#include "roll_program_builder.inl"
