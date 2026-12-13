// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../dispatch/cuda_program_builder.hpp"
#include "../../loops/kernel_layout.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/span.hpp>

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
 * @brief Builds the programs of an operation that shifts its input
 * cyclically along the axes it names, without changing shape or type.
 *
 * It plans with core's @ref roll_layout_plan, the CPU's too: the shift
 * decomposes into `2^k` blocks for `k` shifted axes, each a copy that does
 * not wrap. Each block is a @ref kernel_layout copied by the copy kernel of
 * the element type into itself, which moves words of its size, so the
 * program has no kernel of its own.
 *
 * An output that overlaps its input gives undefined results, as on the CPU.
 *
 * @tparam Op The operation. Its shape rule names the shifted axes, and its
 * type rule has one pivot, which an operand supplies.
 * @tparam ShiftPolicy Provides
 * `static std::size_t shift_amount(std::size_t extent) noexcept`, how far
 * every element of an axis of that extent moves forward.
 */
template <typename Op, typename ShiftPolicy>
class roll_program_builder final
	: public rule_program_builder<
		roll_program_builder<Op, ShiftPolicy>,
		cuda_program_builder,
		Op
	>
{
public:
	roll_program_builder() = default;

	/**
	 * @brief Carve the shift into blocks that copy without wrapping.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return std::vector<kernel_layout> One layout per block, in bytes,
	 * the output first and the input second.
	 */
	std::vector<kernel_layout> make_plan(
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
	 * @param blocks The blocks, moved from.
	 * @param output_element_types The element types of the outputs.
	 * @param input_element_types The element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache. Not read.
	 * @return std::shared_ptr<program> The program.
	 * @throws std::logic_error If there is no copy kernel for the element
	 * type.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		std::vector<kernel_layout> &blocks,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "roll_program_builder.inl"
