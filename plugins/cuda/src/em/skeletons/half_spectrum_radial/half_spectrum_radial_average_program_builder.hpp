// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../dispatch/cuda_program_builder.hpp"
#include "../../../skeletons/batched_core/batched_core_plan.hpp"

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
 * @brief Builds the programs of an operation that averages one or several
 * half spectra of two or three core axes over their frequency shells, as the
 * CPU's `half_spectrum_radial_average_kernel` does, with its bits.
 *
 * It plans as a batched-core program does, by
 * `make_batched_core_layout_plan`, and @ref
 * half_spectrum_radial_average_plan groups the batch elements. A thread
 * sums the elements of one shell of one batch element within one slab, in
 * the CPU's order and in double precision, and a second launch over
 * scratch adds the sums of the slabs in order.
 *
 * The averages may not overlap the half spectra; nothing checks for it.
 *
 * @tparam Op The operation: averages of one core axis from half spectra of
 * two or three. Its type rule has one pivot.
 * @tparam Launchers Its static `get()` returns a
 * @ref half_spectrum_radial_average_launch_table.
 */
template <typename Op, typename Launchers>
class half_spectrum_radial_average_program_builder final
	: public rule_program_builder<
		half_spectrum_radial_average_program_builder<Op, Launchers>,
		cuda_program_builder,
		Op
	>
{
public:
	half_spectrum_radial_average_program_builder() = default;

	/**
	 * @brief Split the operands into their batch axes and their cores.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The descriptors of the outputs.
	 * @param input_descriptors The descriptors of the inputs.
	 * @return batched_core_plan The plan of the batch elements and cores.
	 * @throws std::invalid_argument As @ref batched_core_layout_plan does.
	 */
	batched_core_plan make_plan(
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
		batched_core_plan &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cuda
} // namespace rexlib

#include "half_spectrum_radial_average_program_builder.inl"
