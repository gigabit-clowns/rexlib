// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/prepared_volume_plan.hpp>

#include <rexlib/backends/cpu/dispatch/cpu_program_builder.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/rule_program_builder.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/operation/type_rule/rule_type_dispatch.hpp>
#include <rexlib/core/span.hpp>

#include <memory>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Builds the program of an extraction of slices from the spectrum
 * of a volume.
 *
 * The program reads the prepared forms of the volumes the program cache
 * keeps, which every program reading a volume shares.
 *
 * @tparam Op The operation. Its inputs are the volume, the transform and
 * the radial weights, its output is the slice, and it provides
 * `get_window()`.
 *
 * @see slice_extraction_functor
 */
template <typename Op>
class slice_extraction_program_builder final
	: public rule_program_builder<
		slice_extraction_program_builder<Op>,
		cpu_program_builder,
		Op,
		rule_always_supported
	>
{
public:
	slice_extraction_program_builder() noexcept = default;

	/**
	 * @brief Split every operand into its batch axes and its core.
	 *
	 * @param operation The operation.
	 * @param output_descriptors The output operand descriptors.
	 * @param input_descriptors The input operand descriptors.
	 * @return prepared_volume_plan<batched_core_layout_plan> The planned
	 * iteration and the volume operand.
	 */
	prepared_volume_plan<batched_core_layout_plan> make_plan(
		const Op &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors
	) const;

	/**
	 * @brief Build the program running the extraction.
	 *
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param plan The planned iteration, moved from.
	 * @param output_element_types Element types of the outputs.
	 * @param input_element_types Element types of the inputs.
	 * @param queue The queue the program is built for. Not read.
	 * @param cache The program cache holding the prepared volumes, or null
	 * for prepared volumes of the program's own.
	 * @return std::shared_ptr<program> The program.
	 */
	template <typename... Outs, typename... Ins>
	std::shared_ptr<program> make_program(
		const Op &operation,
		prepared_volume_plan<batched_core_layout_plan> &plan,
		type_list<Outs...> output_element_types,
		type_list<Ins...> input_element_types,
		command_queue &queue,
		program_cache *cache
	) const;
};

} // namespace cpu
} // namespace rexlib

#include "slice_extraction_program_builder.inl"
